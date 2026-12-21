/*
 * papagayo-vosk - the listening helper of Papagayo's automatic synchronization.
 *
 * Papagayo runs this small program to recognize where the words of the text are
 * in the sound, with the free speech recognition library Vosk (Apache 2.0).
 * It is a separate program so that Vosk keeps its own runtime DLLs (they differ
 * from Qt's) and so that a problem in the recognition never closes Papagayo.
 *
 *   papagayo-vosk <model folder> <sound.raw> <words.json>
 *
 *   sound.raw  : the sound, 16 kHz, mono, signed 16-bit little-endian samples
 *   words.json : the words to listen for, a JSON list in UTF-8 (Vosk grammar),
 *                or "-" to listen freely
 *
 * Output (stdout, one line each):
 *   P <percent>        progress
 *   J <json>           a Vosk result (words with their start and end, in seconds)
 *   E <message>        an error (the exit code is then not 0)
 *
 * libvosk is loaded at run time from the folder of this program (Windows:
 * libvosk.dll and its DLLs next to papagayo-vosk.exe; elsewhere: libvosk.so,
 * or the file named by the environment variable PAPAGAYO_VOSK_LIB).
 *
 * Papagayo 2.1 - (c) 2026 Stephan Lemaire - GNU GPL version 3.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
#else
#include <dlfcn.h>
#include <limits.h>
#include <unistd.h>
#endif

typedef void *(*model_new_t)(const char *);
typedef void (*model_free_t)(void *);
typedef void *(*rec_new_t)(void *, float);
typedef void *(*rec_new_grm_t)(void *, float, const char *);
typedef void (*rec_set_words_t)(void *, int);
typedef int (*rec_accept_s_t)(void *, const short *, int);
typedef const char *(*rec_result_t)(void *);
typedef void (*rec_free_t)(void *);
typedef void (*set_log_level_t)(int);

static void say(const char *kind, const char *text)
{
	/* one line per message: the line breaks of Vosk's JSON become spaces */
	fputs(kind, stdout);
	fputc(' ', stdout);
	for (const char *c = text; *c; c++)
		fputc((*c == '\n' || *c == '\r') ? ' ' : *c, stdout);
	fputc('\n', stdout);
	fflush(stdout);
}

static int fail(const char *message)
{
	say("E", message);
	return 1;
}

#ifdef _WIN32
/* A path Vosk can open: Vosk takes "narrow" paths, which cannot hold every
   character of a Windows path (accents in a user name...): the short 8.3 form
   is pure ASCII when the disk keeps short names. */
static char *NarrowPath(const wchar_t *path)
{
	wchar_t shortPath[MAX_PATH * 2];
	const wchar_t *use = path;
	DWORD n = GetShortPathNameW(path, shortPath, MAX_PATH * 2);
	if (n > 0 && n < MAX_PATH * 2)
		use = shortPath;
	int size = WideCharToMultiByte(CP_ACP, 0, use, -1, NULL, 0, NULL, NULL);
	char *out = (char *)malloc(size > 0 ? size : 1);
	if (size <= 0 || !WideCharToMultiByte(CP_ACP, 0, use, -1, out, size, NULL, NULL))
		out[0] = 0;
	return out;
}
#endif

static void *Symbol(void *lib, const char *name)
{
#ifdef _WIN32
	return (void *)GetProcAddress((HMODULE)lib, name);
#else
	return dlsym(lib, name);
#endif
}

#ifdef _WIN32
int wmain(int argc, wchar_t **wargv)
#else
int main(int argc, char **argv)
#endif
{
	if (argc < 4)
		return fail("usage: papagayo-vosk <model folder> <sound.raw> <words.json | ->");

	/* --- the library --- */
	void *lib = NULL;
#ifdef _WIN32
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
	{
		wchar_t dir[MAX_PATH * 2];
		DWORD n = GetModuleFileNameW(NULL, dir, MAX_PATH * 2);
		wchar_t *slash = (n > 0) ? wcsrchr(dir, L'\\') : NULL;
		if (slash)
		{
			wcscpy(slash + 1, L"libvosk.dll");
			/* the DLLs of libvosk are searched in its own folder */
			lib = (void *)LoadLibraryExW(dir, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
		}
		if (!lib)
			lib = (void *)LoadLibraryW(L"libvosk.dll");
	}
	if (!lib)
		return fail("libvosk.dll not found next to papagayo-vosk.exe");
	char *modelPath = NarrowPath(wargv[1]);
	FILE *sound = _wfopen(wargv[2], L"rb");
	FILE *words = (wcscmp(wargv[3], L"-") == 0) ? NULL : _wfopen(wargv[3], L"rb");
	int wantWords = wcscmp(wargv[3], L"-") != 0;
#else
	const char *libPath = getenv("PAPAGAYO_VOSK_LIB");
	if (libPath && *libPath)
		lib = dlopen(libPath, RTLD_NOW);
	if (!lib)
	{
		char self[PATH_MAX];
		ssize_t n = readlink("/proc/self/exe", self, sizeof(self) - 32);
		if (n > 0)
		{
			self[n] = 0;
			char *slash = strrchr(self, '/');
			if (slash)
			{
				strcpy(slash + 1, "libvosk.so");
				lib = dlopen(self, RTLD_NOW);
			}
		}
	}
	if (!lib)
		lib = dlopen("libvosk.so", RTLD_NOW);
	if (!lib)
		return fail("libvosk.so not found (set PAPAGAYO_VOSK_LIB)");
	char *modelPath = argv[1];
	FILE *sound = fopen(argv[2], "rb");
	FILE *words = (strcmp(argv[3], "-") == 0) ? NULL : fopen(argv[3], "rb");
	int wantWords = strcmp(argv[3], "-") != 0;
#endif

	model_new_t model_new = (model_new_t)Symbol(lib, "vosk_model_new");
	model_free_t model_free = (model_free_t)Symbol(lib, "vosk_model_free");
	rec_new_t rec_new = (rec_new_t)Symbol(lib, "vosk_recognizer_new");
	rec_new_grm_t rec_new_grm = (rec_new_grm_t)Symbol(lib, "vosk_recognizer_new_grm");
	rec_set_words_t rec_set_words = (rec_set_words_t)Symbol(lib, "vosk_recognizer_set_words");
	rec_accept_s_t rec_accept = (rec_accept_s_t)Symbol(lib, "vosk_recognizer_accept_waveform_s");
	rec_result_t rec_result = (rec_result_t)Symbol(lib, "vosk_recognizer_result");
	rec_result_t rec_final = (rec_result_t)Symbol(lib, "vosk_recognizer_final_result");
	rec_free_t rec_free = (rec_free_t)Symbol(lib, "vosk_recognizer_free");
	set_log_level_t set_log_level = (set_log_level_t)Symbol(lib, "vosk_set_log_level");
	if (!model_new || !model_free || !rec_new || !rec_new_grm || !rec_set_words || !rec_accept
		|| !rec_result || !rec_final || !rec_free)
		return fail("libvosk: missing functions (wrong version?)");
	if (set_log_level)
		set_log_level(-1);

	if (!sound)
		return fail("cannot open the sound file");
	if (wantWords && !words)
		return fail("cannot open the words file");

	/* --- the words to listen for --- */
	char *grammar = NULL;
	if (words)
	{
		fseek(words, 0, SEEK_END);
		long size = ftell(words);
		fseek(words, 0, SEEK_SET);
		grammar = (char *)malloc(size + 1);
		size_t got = fread(grammar, 1, size, words);
		grammar[got] = 0;
		fclose(words);
	}

	/* --- the model --- */
	say("P", "0");
	void *model = model_new(modelPath);
	if (!model)
		return fail("cannot load the recognition model");
	void *rec = grammar ? rec_new_grm(model, 16000.0f, grammar) : rec_new(model, 16000.0f);
	if (!rec)
		return fail("cannot start the recognition");
	rec_set_words(rec, 1);

	/* --- listening --- */
	fseek(sound, 0, SEEK_END);
	long total = ftell(sound) / 2;
	fseek(sound, 0, SEEK_SET);
	short chunk[8000];
	long done = 0;
	int lastPercent = -1;
	size_t n;
	while ((n = fread(chunk, sizeof(short), 8000, sound)) > 0)
	{
		if (rec_accept(rec, chunk, (int)n))
			say("J", rec_result(rec));
		done += (long)n;
		int percent = total > 0 ? (int)(done * 100 / total) : 100;
		if (percent != lastPercent)
		{
			char text[16];
			snprintf(text, sizeof(text), "%d", percent);
			say("P", text);
			lastPercent = percent;
		}
	}
	say("J", rec_final(rec));
	fclose(sound);
	rec_free(rec);
	model_free(model);
	free(grammar);
	return 0;
}
