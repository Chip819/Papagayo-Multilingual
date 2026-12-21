/*
 * papagayo-vocals: isolates the voice of a song with an MDX-Net model (such as Kim_Vocal_2.onnx from
 * Ultimate Vocal Remover), run by ONNX Runtime.
 *
 *   papagayo-vocals <model.onnx> <song.f32> <voice.f32>
 *
 * The sound files are raw 32-bit floats, 44 100 Hz, stereo, interleaved (left, right, left...).
 * Output lines: "D GPU <name>" or "D CPU" (where the model runs), "P <percent>" while working,
 * "T <seconds of spectrograms> <seconds of model>" (for information), then "OK", or "E <message>".
 *
 * On Windows, with the DirectML build of ONNX Runtime (onnxruntime.dll + DirectML.dll), the model runs
 * on the graphics card (any DirectX 12 card: NVIDIA, AMD, Intel), the one with the most video memory;
 * if that is not possible, on the processor. PAPAGAYO_VOCALS_CPU=1 forces the processor.
 *
 * ONNX Runtime (onnxruntime.dll / libonnxruntime.so) is loaded when the program starts, from the
 * folder of the program (or the file named by PAPAGAYO_ORT_LIB), so that Papagayo starts even
 * without it. Its C API is used: it has no C++ objects, any compiler can call it.
 *
 * Copyright (C) 2026 Stéphan Lemaire. Part of Papagayo 2.1 Multilingual.
 */

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <time.h>
#ifdef _WIN32
#define COBJMACROS
#include <windows.h>
#include <dxgi.h>
/* (MinGW's sal.h already defines these annotations; ONNX Runtime's header defines them again) */
#undef _Check_return_
#undef _In_reads_
#undef _In_reads_opt_
#undef _Inout_updates_
#undef _Inout_updates_all_
#undef _Out_writes_
#undef _Out_writes_all_
#undef _Out_writes_bytes_all_
#undef _Out_writes_opt_
#undef _Outptr_result_buffer_maybenull_
#undef _Success_
#else
#include <dlfcn.h>
#include <unistd.h>
#endif

#include "onnxruntime_c_api.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* the model: MDX-Net, 44 100 Hz stereo, spectrogram of 7680 points, 3072 frequencies x 256 frames */
#define N_FFT 7680
#define HOP 1024
#define DIM_F 3072
#define DIM_T 256
#define CHUNK (HOP * (DIM_T - 1))  /* 261 120 samples, about 5.9 s */
#define TRIM (N_FFT / 2)           /* the edges of each chunk are less precise: dropped */
#define GEN (CHUNK - 2 * TRIM)     /* the samples kept from each chunk */
#define COMPENSATE 1.009           /* (UVR's volume correction for Kim_Vocal_2) */

static void fail(const char *msg)
{
	printf("E %s\n", msg);
	fflush(stdout);
	exit(1);
}

/* ---------------------------------------------------------------------------------------------- */
/* FFT of any size made of small factors (7680 = 2^9 x 3 x 5): recursive, mixed radix */

typedef struct
{
	double re, im;
} cpx;

static int gFactors[32], gFactorCount;
static cpx *gTwiddles; /* exp(-2 pi i k / N) */

static void fft_init(int n)
{
	int f = 0;
	while (n > 1)
	{
		int p = (n % 4 == 0) ? 4 : (n % 2 == 0) ? 2 : (n % 3 == 0) ? 3 : (n % 5 == 0) ? 5 : n;
		gFactors[f++] = p;
		n /= p;
	}
	gFactorCount = f;
	gTwiddles = malloc(sizeof(cpx) * N_FFT);
	for (int k = 0; k < N_FFT; k++)
	{
		gTwiddles[k].re = cos(-2 * M_PI * k / N_FFT);
		gTwiddles[k].im = sin(-2 * M_PI * k / N_FFT);
	}
}

/* out[0..n) = DFT of in[0], in[stride], ...; inverse: conjugated twiddles (no 1/N) */
static void fft_rec(cpx *out, const cpx *in, int n, int stride, const int *factor, int inverse)
{
	int p = factor[0], m = n / p;
	if (m == 1)
	{
		for (int k = 0; k < p; k++)
			out[k] = in[k * stride];
	}
	else
	{
		for (int q = 0; q < p; q++)
			fft_rec(out + q * m, in + q * stride, m, stride * p, factor + 1, inverse);
	}
	int step = N_FFT / n; /* twiddle of this size: exp(-2 pi i x / n) = gTwiddles[x * step] */
	cpx tmp[8];
	for (int k = 0; k < m; k++)
	{
		for (int q = 0; q < p; q++)
		{
			cpx v = out[q * m + k];
			cpx w = gTwiddles[((q * k) % n) * step];
			if (inverse)
				w.im = -w.im;
			tmp[q].re = v.re * w.re - v.im * w.im;
			tmp[q].im = v.re * w.im + v.im * w.re;
		}
		for (int r = 0; r < p; r++)
		{
			cpx s = {0, 0};
			for (int q = 0; q < p; q++)
			{
				cpx w = gTwiddles[((q * r) % p) * (N_FFT / p)];
				if (inverse)
					w.im = -w.im;
				s.re += tmp[q].re * w.re - tmp[q].im * w.im;
				s.im += tmp[q].re * w.im + tmp[q].im * w.re;
			}
			out[r * m + k] = s;
		}
	}
}

static void fft(cpx *out, const cpx *in, int inverse)
{
	fft_rec(out, in, N_FFT, 1, gFactors, inverse);
}

/* ---------------------------------------------------------------------------------------------- */
/* files */

#ifdef _WIN32
static FILE *open_file(const wchar_t *path, const wchar_t *mode)
{
	return _wfopen(path, mode);
}
#define ARGCHAR wchar_t
#define T(s) L##s
#else
static FILE *open_file(const char *path, const char *mode)
{
	return fopen(path, mode);
}
#define ARGCHAR char
#define T(s) s
#endif

static float *read_sound(const ARGCHAR *path, long *frames)
{
	FILE *f = open_file(path, T("rb"));
	if (!f)
		fail("cannot read the sound");
	fseek(f, 0, SEEK_END);
	long bytes = ftell(f);
	fseek(f, 0, SEEK_SET);
	*frames = bytes / (2 * (long)sizeof(float));
	float *data = malloc(sizeof(float) * 2 * (*frames + 1));
	if (!data || fread(data, sizeof(float) * 2, *frames, f) != (size_t)*frames)
		fail("cannot read the sound");
	fclose(f);
	return data;
}

/* ---------------------------------------------------------------------------------------------- */
/* ONNX Runtime */

static double now(void)
{
#ifdef _WIN32
	LARGE_INTEGER f, c;
	QueryPerformanceFrequency(&f);
	QueryPerformanceCounter(&c);
	return (double)c.QuadPart / f.QuadPart;
#else
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec * 1e-9;
#endif
}

#ifdef _WIN32
/* the graphics card with the most video memory (a laptop often lists its built-in chip first);
   its number is the one DirectML takes. -1 if there is none. */
static int best_adapter(char *name, int size)
{
	static const GUID iidFactory1 = {0x770aae78, 0xf26f, 0x4dba, {0xa8, 0x29, 0x25, 0x3c, 0x83, 0xd1, 0xb3, 0x87}};
	typedef HRESULT(WINAPI * CreateFactoryFn)(REFIID, void **);
	HMODULE dxgi = LoadLibraryW(L"dxgi.dll");
	CreateFactoryFn create = dxgi ? (CreateFactoryFn)(void (*)(void))GetProcAddress(dxgi, "CreateDXGIFactory1") : NULL;
	IDXGIFactory1 *factory = NULL;
	if (!create || FAILED(create(&iidFactory1, (void **)&factory)))
		return -1;
	int best = -1;
	SIZE_T bestMemory = 0;
	IDXGIAdapter1 *adapter;
	for (UINT i = 0; IDXGIFactory1_EnumAdapters1(factory, i, &adapter) != DXGI_ERROR_NOT_FOUND; i++)
	{
		DXGI_ADAPTER_DESC1 desc;
		if (SUCCEEDED(IDXGIAdapter1_GetDesc1(adapter, &desc)) && !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
			&& (best < 0 || desc.DedicatedVideoMemory > bestMemory))
		{
			best = (int)i;
			bestMemory = desc.DedicatedVideoMemory;
			WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, size, NULL, NULL);
		}
		IDXGIAdapter1_Release(adapter);
	}
	IDXGIFactory1_Release(factory);
	return best;
}
#endif

static const OrtApi *ort;
static void *ortLibrary;

static void check(OrtStatus *status)
{
	if (status)
	{
		char msg[600];
		snprintf(msg, sizeof msg, "ONNX Runtime: %s", ort->GetErrorMessage(status));
		ort->ReleaseStatus(status);
		fail(msg);
	}
}

static void load_ort(const ARGCHAR *self)
{
	typedef const OrtApiBase *(ORT_API_CALL * GetApiBaseFn)(void);
	GetApiBaseFn getBase = NULL;
#ifdef _WIN32
	wchar_t path[4096];
	const wchar_t *env = _wgetenv(L"PAPAGAYO_ORT_LIB");
	if (env && *env)
		wcsncpy(path, env, 4000);
	else
	{
		GetModuleFileNameW(NULL, path, 4000);
		wchar_t *slash = wcsrchr(path, L'\\');
		if (slash)
			slash[1] = 0;
		wcscat(path, L"onnxruntime.dll");
	}
	(void)self;
	/* the DLLs it needs (Visual C++ runtime) are looked for next to it first */
	HMODULE lib = LoadLibraryExW(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
	if (!lib)
	{
		DWORD err = GetLastError();
		if (err == ERROR_MOD_NOT_FOUND && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES)
			fail("VCRUNTIME: onnxruntime.dll needs the Microsoft Visual C++ Redistributable (x64)");
		fail("cannot load onnxruntime.dll");
	}
	getBase = (GetApiBaseFn)(void (*)(void))GetProcAddress(lib, "OrtGetApiBase");
	ortLibrary = (void *)lib;
#else
	char path[4096];
	const char *env = getenv("PAPAGAYO_ORT_LIB");
	if (env && *env)
		snprintf(path, sizeof path, "%s", env);
	else
	{
		ssize_t len = readlink("/proc/self/exe", path, sizeof path - 40);
		if (len <= 0)
			snprintf(path, sizeof path, "%s", self);
		else
			path[len] = 0;
		char *slash = strrchr(path, '/');
		if (slash)
			slash[1] = 0;
		else
			path[0] = 0;
		strcat(path, "libonnxruntime.so");
	}
	void *lib = dlopen(path, RTLD_NOW);
	if (!lib)
		fail("cannot load libonnxruntime.so");
	getBase = (GetApiBaseFn)dlsym(lib, "OrtGetApiBase");
	ortLibrary = lib;
#endif
	if (!getBase)
		fail("OrtGetApiBase not found");
	/* (an older API version: works with older and newer ONNX Runtime alike) */
	ort = getBase()->GetApi(14);
	if (!ort)
		fail("this ONNX Runtime is too old");
}

/* ---------------------------------------------------------------------------------------------- */

#ifdef _WIN32
int wmain(int argc, wchar_t **argv)
#else
int main(int argc, char **argv)
#endif
{
	setvbuf(stdout, NULL, _IOLBF, 0);
	if (argc != 4)
		fail("usage: papagayo-vocals <model.onnx> <song.f32> <voice.f32>");
	load_ort(argv[0]);
	fft_init(N_FFT);

	long frames;
	float *song = read_sound(argv[2], &frames);
	if (frames <= 0)
		fail("the sound is empty");

	OrtEnv *env;
	OrtSessionOptions *options;
	OrtSession *session;
	check(ort->CreateEnv(ORT_LOGGING_LEVEL_ERROR, "papagayo", &env));
	session = NULL;
#ifdef _WIN32
	/* on the graphics card, with DirectML, if this ONNX Runtime has it */
	typedef OrtStatus *(ORT_API_CALL * AppendDmlFn)(OrtSessionOptions *, int);
	AppendDmlFn appendDml = (AppendDmlFn)(void (*)(void))GetProcAddress((HMODULE)ortLibrary, "OrtSessionOptionsAppendExecutionProvider_DML");
	const wchar_t *forceCpu = _wgetenv(L"PAPAGAYO_VOCALS_CPU");
	char cardName[256] = "";
	int card = (appendDml && !(forceCpu && *forceCpu == L'1')) ? best_adapter(cardName, sizeof cardName) : -1;
	if (card >= 0)
	{
		OrtStatus *status = NULL;
		check(ort->CreateSessionOptions(&options));
		/* (what DirectML needs) */
		check(ort->DisableMemPattern(options));
		check(ort->SetSessionExecutionMode(options, ORT_SEQUENTIAL));
		check(ort->SetSessionGraphOptimizationLevel(options, ORT_ENABLE_ALL));
		status = appendDml(options, card);
		if (!status)
			status = ort->CreateSession(env, argv[1], options, &session);
		if (status)
		{ /* no: on the processor */
			ort->ReleaseStatus(status);
			session = NULL;
		}
		ort->ReleaseSessionOptions(options);
		if (session)
			printf("D GPU %s\n", cardName);
	}
#else
	(void)ortLibrary;
#endif
	if (!session)
	{
		check(ort->CreateSessionOptions(&options));
		check(ort->SetIntraOpNumThreads(options, 0)); /* (0: every core) */
		check(ort->SetSessionGraphOptimizationLevel(options, ORT_ENABLE_ALL));
		check(ort->CreateSession(env, argv[1], options, &session));
		printf("D CPU\n");
	}
	fflush(stdout);
	OrtAllocator *allocator;
	check(ort->GetAllocatorWithDefaultOptions(&allocator));
	char *inputName, *outputName;
	check(ort->SessionGetInputName(session, 0, allocator, &inputName));
	check(ort->SessionGetOutputName(session, 0, allocator, &outputName));
	OrtMemoryInfo *memory;
	check(ort->CreateCpuMemoryInfo(OrtArenaAllocator, OrtMemTypeDefault, &memory));

	/* the song with TRIM samples of silence before, and enough after for whole chunks */
	long pad = GEN + TRIM - (frames % GEN);
	long total = TRIM + frames + pad;
	float *mix = calloc((size_t)total * 2, sizeof(float));
	float *voice = calloc((size_t)frames * 2, sizeof(float));
	if (!mix || !voice)
		fail("not enough memory");
	memcpy(mix + 2 * TRIM, song, sizeof(float) * 2 * frames);
	free(song);

	double window[N_FFT];
	for (int i = 0; i < N_FFT; i++)
		window[i] = 0.5 - 0.5 * cos(2 * M_PI * i / N_FFT); /* periodic Hann */
	float *input = malloc(sizeof(float) * 4 * DIM_F * DIM_T);
	cpx *padded = malloc(sizeof(cpx) * (CHUNK + N_FFT));
	cpx *sum = malloc(sizeof(cpx) * (CHUNK + N_FFT));
	double *wsum = malloc(sizeof(double) * (CHUNK + N_FFT));
	cpx *a = malloc(sizeof(cpx) * N_FFT), *b = malloc(sizeof(cpx) * N_FFT);
	const int64_t shape[4] = {1, 4, DIM_F, DIM_T};

	long chunks = (total - CHUNK) / GEN + 1, done = 0;
	double fftTime = 0, modelTime = 0, t;
	for (long start = 0; start + CHUNK <= total; start += GEN, done++)
	{
		printf("P %ld\n", done * 100 / chunks);
		fflush(stdout);
		t = now();
		/* spectrogram of both channels (centred frames: the chunk is mirrored at its edges). The two
		   channels go through one FFT together, left as the real part and right as the imaginary
		   part, then are separated: half the work. */
		for (int i = 0; i < CHUNK + N_FFT; i++)
		{
			long j = i - N_FFT / 2;
			if (j < 0)
				j = -j;
			if (j >= CHUNK)
				j = 2 * (CHUNK - 1) - j;
			padded[i].re = mix[(start + j) * 2];
			padded[i].im = mix[(start + j) * 2 + 1];
		}
		for (int fr = 0; fr < DIM_T; fr++)
		{
			for (int i = 0; i < N_FFT; i++)
			{
				a[i].re = padded[fr * HOP + i].re * window[i];
				a[i].im = padded[fr * HOP + i].im * window[i];
			}
			fft(b, a, 0);
			for (int f = 0; f < DIM_F; f++)
			{
				cpx z = b[f], m = b[f == 0 ? 0 : N_FFT - f]; /* left = (z + conj m) / 2, right = (z - conj m) / 2i */
				input[(0 * DIM_F + f) * DIM_T + fr] = (float)((z.re + m.re) / 2);
				input[(1 * DIM_F + f) * DIM_T + fr] = (float)((z.im - m.im) / 2);
				input[(2 * DIM_F + f) * DIM_T + fr] = (float)((z.im + m.im) / 2);
				input[(3 * DIM_F + f) * DIM_T + fr] = (float)(-(z.re - m.re) / 2);
			}
		}
		fftTime += now() - t;
		t = now();
		OrtValue *in = NULL, *out = NULL;
		check(ort->CreateTensorWithDataAsOrtValue(memory, input, sizeof(float) * 4 * DIM_F * DIM_T, shape, 4,
												  ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT, &in));
		const char *inNames[1] = {inputName}, *outNames[1] = {outputName};
		check(ort->Run(session, NULL, inNames, (const OrtValue *const *)&in, 1, outNames, 1, &out));
		float *spec;
		check(ort->GetTensorMutableData(out, (void **)&spec));
		modelTime += now() - t;
		t = now();
		/* back to sound: inverse of each frame (both channels together again: left + i right),
		   overlapped and added */
		memset(sum, 0, sizeof(cpx) * (CHUNK + N_FFT));
		memset(wsum, 0, sizeof(double) * (CHUNK + N_FFT));
		for (int fr = 0; fr < DIM_T; fr++)
		{
			for (int f = 0; f < N_FFT; f++)
				a[f].re = a[f].im = 0;
			for (int f = 0; f < DIM_F; f++)
			{
				double lr = spec[(0 * DIM_F + f) * DIM_T + fr], li = (f == 0) ? 0 : spec[(1 * DIM_F + f) * DIM_T + fr];
				double rr = spec[(2 * DIM_F + f) * DIM_T + fr], ri = (f == 0) ? 0 : spec[(3 * DIM_F + f) * DIM_T + fr];
				/* Y[f] = L[f] + i R[f]; Y[N - f] = conj(L[f]) + i conj(R[f]) */
				a[f].re = lr - ri;
				a[f].im = li + rr;
				if (f > 0)
				{
					a[N_FFT - f].re = lr + ri;
					a[N_FFT - f].im = -li + rr;
				}
			}
			fft(b, a, 1);
			for (int i = 0; i < N_FFT; i++)
			{
				sum[fr * HOP + i].re += b[i].re / N_FFT * window[i];
				sum[fr * HOP + i].im += b[i].im / N_FFT * window[i];
				wsum[fr * HOP + i] += window[i] * window[i];
			}
		}
		for (long i = TRIM; i < CHUNK - TRIM; i++)
		{
			long at = start + i - TRIM; /* (the song starts at TRIM in `mix`) */
			if (at >= frames)
				break;
			double w = wsum[i + N_FFT / 2];
			w = (w > 1e-8 ? w : 1e-8) / COMPENSATE;
			voice[at * 2] = (float)(sum[i + N_FFT / 2].re / w);
			voice[at * 2 + 1] = (float)(sum[i + N_FFT / 2].im / w);
		}
		ort->ReleaseValue(out);
		ort->ReleaseValue(in);
		fftTime += now() - t;
	}
	printf("T %.1f %.1f\n", fftTime, modelTime);

	FILE *f = open_file(argv[3], T("wb"));
	if (!f || fwrite(voice, sizeof(float) * 2, frames, f) != (size_t)frames)
		fail("cannot write the voice");
	fclose(f);
	printf("P 100\nOK\n");
	fflush(stdout);
	return 0;
}
