TITLE = "Papagayo Tutorial"
INTRO = ("Papagayo lip-syncs a character with a recorded voice: you give it a sound and the spoken text, it breaks the "
         "text down into <i>mouths</i> (phonemes) and places them on the timeline. You then adjust the timing with the "
         "mouse and export the result to your animation program or to xLights. This tutorial shows every feature, in "
         "the order you use them.")

CHAPTERS = [
("window", "1. The Papagayo window", """
{img:main_numbered|The main window with a project open}
<ol>
<li><b>The menus</b>: [[File]], [[Edit]], [[View]], [[Playback]], [[Help]].</li>
<li><b>The toolbar</b>: file, playback, zoom and selection (see chapter 7).</li>
<li><b>The timeline</b>: the waveform, the ruler in frames, the <span style="color:#5a9a2a">phrases in green</span>,
the <span style="color:#c77a20">words in orange</span> and the <span style="color:#b0507a">mouths in pink</span>.</li>
<li><b>The mouth</b> for the frame under the cursor.</li>
<li><b>The mouth set</b> used for the preview.</li>
<li><b>The name of the voice</b>.</li>
<li><b>The overview of the whole song</b>, with the red cursor and the selection.</li>
<li><b>The spoken text</b> of the voice.</li>
<li><b>The breakdown language</b> of the voice and the [[Breakdown]] button.</li>
<li><b>Export</b>: the format and the [[Export...]] button.</li>
<li><b>The list of voices</b> in the project.</li>
<li><b>The frames per second</b> (FPS) of the project.</li>
</ol>
"""),

("open", "2. Opening a sound or a project", """
<p>Use [[File]] → [[Open]] (Ctrl+O), or simply drop a file on the window. Papagayo reads <b>WAV</b>, <b>AIFF</b> and
<b>MP3</b> sounds, and its own <b>.pgo</b> projects.</p>
<p>When you open a <b>song</b> (not a .pgo project), Papagayo first asks for the <b>frames per second</b> of the new project, with the usual choices: 20 or 40 for xLights (50 ms or 25 ms timing), 24 for film, 25 or 30 for video… The last choice is proposed. It then offers to <b>save the project</b> right away, next to the song and with the same name. <b>Cancel</b> in the first question opens nothing.</p>
<p>To start a new project, use [[File]] → [[New Project...]] (Ctrl+N) and choose the song: the questions above follow. After saving, Papagayo offers to open a <b>lyrics file</b> (.txt, one phrase per line): its text goes straight into the voice.</p>
{img:new_fps|The frame-rate question for a new project}
{img:menu_file|The File menu and its recent projects}
<ul>
<li>[[Open Recent]]: the last 10 projects. A project that cannot be found is greyed out; [[Clear List]] empties the list.</li>
<li>[[Open Project Folder]]: opens the folder of the project in Explorer, with the .pgo file selected.
The same button is to the right of [[Save]] in the toolbar.</li>
<li>[[Close]] (Ctrl+W): closes the project (Papagayo offers to save any changes).</li>
</ul>
<h3>A sound that was moved or renamed</h3>
<p>If the sound of a project is no longer where it was, Papagayo looks for it next to the project, in its subfolders
and in the folder above. If it finds it, it offers to use it; otherwise [[Locate...]] lets you pick it.
Then save the project to keep the new location.</p>
{img:relink|The sound was found somewhere else}
<p class="tip">Each song opens again at the same zoom and position as when it was last closed.
The first time, the whole waveform is shown.</p>
"""),

("text", "3. The text and the breakdown", """
<p>Type what the voice says in [[Spoken text:]]. <b>Each line becomes a phrase</b> (in green). Papagayo immediately
breaks every word down into mouths, in the language chosen under the text.</p>
{img:bottom_row|The breakdown language, the Breakdown button and export}
{img:voice_languages|The breakdown languages}
<ul>
<li><b>English</b>: with a pronunciation dictionary of more than 100,000 words.</li>
<li><b>Français</b>: with reading rules, including <b>liaisons</b> ("les‿amis" adds a z to "les").</li>
<li><b>Español</b> and <b>Italiano</b>: with reading rules (these languages are read as they are written).</li>
</ul>
<p>Changing the text does not move what is already timed: only the phrases that changed are redone.
The [[Breakdown]] button recomputes the whole voice (timing adjusted by hand is then lost).</p>
{img:waveform|Phrases, words and mouths on the timeline}
"""),

("timing", "4. Adjusting the timing", """
<h3>Automatic synchronization</h3>
<p>The [[Synchronize With the Sound...]] button (next to [[Breakdown]], also in the [[Edit]] menu) listens to the song and places the phrases, words and mouths by itself, where they are heard. It works in English, French, Spanish and Italian, following the language of the voice (bottom left).</p>
<ul>
<li>Before starting, Papagayo warns that the timing done so far will be replaced (the question can be turned off: [[Ask Before Synchronizing]], [[Edit]] menu).</li>
<li>The first time for a language, Papagayo offers to download its speech recognition model (about 40 MB, only once). Without Internet, download it elsewhere and choose [[I Already Have the .zip File...]].</li>
<li>With an In/Out selection, only the phrases of the selection are synchronized.</li>
<li>The words Papagayo did not recognize are placed between their neighbours and <b>outlined in red</b>: check them and move them if needed (the red goes away as soon as you move them).</li>
<li>Ctrl+Z undoes the whole synchronization.</li>
<li>With music, the result is less precise: a track of the voice alone gives the best results. Tick [[Isolate the voice first (song with music; takes a while the first time)]] in the warning (or [[Isolate the Voice Before Synchronizing]], [[Edit]] menu): Papagayo first removes the music, with the free voice isolation model of Ultimate Vocal Remover (64 MB, downloaded once). On a graphics card (DirectX 12: NVIDIA, AMD, Intel) it takes from a few seconds to a minute or two; on the processor alone, several minutes; the window shows where it runs and the time left; the voice is then kept next to the song (<i>song (voice).wav</i>) and the next times are immediate. The project keeps the real song.</li>
</ul>
{img:autosync_warning|The warning before synchronizing}
{img:autosync_model|The first time: the model of the language}
{img:autosync_result|The result}
{img:autosync_waveform|The words not recognized, outlined in red}
<h3>Adjusting by hand</h3>
<p>Drag phrases, words and mouths with the mouse to put them exactly on the sound.
When the mouse is over a phrase or a word, <b>the part a click would grab turns darker</b>:</p>
{img:hover_start|The start: stretch it}
{img:hover_middle|The middle: move it all}
{img:hover_end|The end: stretch it}
<ul>
<li>Moving a <b>phrase</b> also moves its words and mouths; stretching a phrase spreads them again.</li>
<li>Moving a <b>word</b> moves its mouths; a <b>mouth</b> moves on its own.</li>
<li>Near the edge of the window, the waveform scrolls by itself while you drag.</li>
<li>The <b>upper half of a word</b> always moves it whole, even a short one; its lower half stretches its edges.</li>
<li>While a phrase is held, two thin <b>dark green lines</b> go down from its ends to the bottom of the waveform (above the mouths), to line it up with the sound.</li>
<li>While you drag, <b>the cursor stays where it is</b>, without sound: put it on the right spot first, then bring the word against it.</li>
<li>If the In and Out points sit exactly on the edges of the words, stretching the first or the last word <b>takes the selection with it</b>.</li>
<li><b>Double-click</b> a phrase, word or mouth: Papagayo plays it, then puts the cursor back at its start.</li>
</ul>
<p>After a phrase was moved, Papagayo asks whether you agree; <b>No</b> puts everything back.
This question can be turned off (box at the bottom) and on again with [[Edit]] → [[Ask Before Moving a Phrase]].</p>
<h3>Padlocks</h3>
<p>Synchronized or placed by hand, a phrase can be locked: right-click on it → [[Lock This Phrase]] (or [[Edit]] → [[Lock the Phrases of the Selection]], Ctrl+L, for the In/Out selection; [[Unlock the Phrases of the Selection]], Ctrl+Shift+L, removes them): a padlock appears at its end and nothing in it can move any more. While a phrase is locked, the synchronization is not possible: [[Unlock All Phrases]] removes the padlocks, and so does [[Breakdown]]. Padlocks are saved with the project.</p>
{img:question_phrase|The question after moving a phrase}
"""),

("word", "5. Correcting a word", """
<p><b>Right-click a word</b> (in orange) on the timeline:</p>
{img:word_dialog|The word window}
<ul>
<li>Correct the spelling in [[Word:]]: its mouths are worked out again as you type. The word also changes in the
green phrase and in the spoken text, <b>without moving anything</b>.</li>
<li>Adjust the mouths with the buttons (AI, O, E, U, L, WQ, MBP, FV, etc, rest) or in the field. A button puts its mouth at the text cursor (or in place of the selected mouth).</li>
<li>Tick <b>Remember…</b> to save this pronunciation in your personal dictionary: it will be used for this word
in all your projects.</li>
</ul>
"""),

("dictionary", "6. The personal dictionary", """
<p>[[Edit]] → [[Personal Dictionary...]] shows your own pronunciations. They come before the automatic breakdown,
in every project, for the language shown.</p>
{img:dictionary|The personal dictionary}
<p>Add, change or remove words, then OK. The box at the bottom applies the changes to the open project at once.</p>
<p>The <b>same mouth buttons</b> as in the word window are under the list: a click puts the mouth in the [[Mouths]] box of the selected word, at the text cursor. When you type a new word, its mouths are proposed, ready to adjust.</p>
"""),

("listen", "7. Listening", """
{img:toolbar_groups|The toolbar}
<p><b>A</b>: open, save, open the project folder. <b>B</b>: playback. <b>C</b>: zoom.
<b>D</b>: the selection (chapter 8).</p>
<table>
<tr><td class="key">[[Go to Start]]</td><td class="what">The cursor at the start (Home key).</td></tr>
<tr><td class="key">[[Play]]</td><td class="what">Plays from the In point (or the start) to the Out point (or the end).</td></tr>
<tr><td class="key">[[Pause]]</td><td class="what">Pauses; the button stays pressed. Click it again to resume from the same place.</td></tr>
<tr><td class="key">[[Stop]]</td><td class="what">Stops playback.</td></tr>
<tr><td class="key">[[Go to End]]</td><td class="what">The cursor at the end (End key).</td></tr>
<tr><td class="key">[[Loop Selection]]</td><td class="what">Plays the selection over and over (L key); the icon turns green.</td></tr>
<tr><td class="key">1× ▾</td><td class="what">The speed: 1, ¾, ½ or ¼ (the slowed-down sound keeps its pitch).</td></tr>
</table>
<p><b>Click in the waveform</b> (outside the phrases, words and mouths): the cursor goes there, and [[Play]] starts from there. <b>Click and drag</b> to hear the sound under the mouse; when you let go, the cursor goes back to where you clicked.</p>
<p>The <b>space bar</b> works like [[Pause]]: it pauses, and pressed again it starts where the cursor stopped (or from the clicked place; after [[Stop]], from the In point).
The same commands are in the [[Playback]] menu.</p>
{img:menu_playback|The Playback menu and its shortcuts}
"""),

("selection", "8. The In / Out selection", """
<p>The <b>ruler</b> at the top of the timeline chooses the part you work on:</p>
<ul>
<li><b>Drag</b> in the ruler to select (in blue); a <b>click</b> sets the In point, <b>Shift+click</b> the Out point.</li>
<li>A second <b>click</b>, to the right of the In point, sets the Out point there. Once In and Out are set, other clicks in the ruler change nothing (right-click → [[Clear Selection]] to start again).</li>
<li>A <b>double-click</b> inside the selection (in the ruler, or in the waveform between the boxes) zooms on it.</li>
<li>The numbers of the ruler are <b>frame numbers</b> (from 1). [[View]] → [[Ruler in Minutes:Seconds]] shows times instead (where each frame starts).</li>
<li>Drag the small blue flags to adjust In and Out.</li>
<li>Playback then stays in the selection (and loops if the loop is on).</li>
</ul>
{img:ruler_selection|A selection in the ruler}
<p><b>Right-click the ruler</b>: set or remove the points, clear the selection.</p>
{img:menu_ruler|The ruler menu}
<p>The <b>D</b> buttons of the toolbar: [[Go to In Point]] (Shift+I), [[Zoom to Selection]] (Z) and
[[Go to Out Point]] (Shift+O). A <b>right-click on [[Zoom to Selection]]</b> also offers to clear the selection.
All these actions can be undone with Ctrl+Z.</p>
{img:menu_zoomsel|Right-click on the Zoom to Selection button}
"""),

("zoom", "9. Zooming and moving around", """
<ul>
<li>The <b>C</b> buttons: [[Zoom In]], [[Zoom Out]], [[Normal Zoom]] and [[Whole Waveform]] (the whole song in the window).</li>
<li><b>Ctrl + mouse wheel</b> on the waveform: zoom around the mouse.</li>
<li>[[Zoom to Selection]] (Z): the selection fills the window.</li>
</ul>
<p><b>The overview of the whole song</b>, to the right of the voice name, shows the whole waveform with a scale in
seconds, the red cursor, the selection, and a blue frame: the part shown in the big window.
<b>Drag this frame</b> to move along the song.</p>
{img:overview|The song overview and the frame of the visible part}
"""),

("voices", "10. Several voices", """
<p>A project can hold several voices (for example a dialogue between two characters).
Each voice has its own name, text, breakdown language and timing.</p>
{img:voices|The list of voices}
<p>[[New]] adds a voice (Papagayo then asks for its text: [[Open a lyrics file (.txt)...]], [[Copy the text of the voice:]] another voice that already has text, with its language, or [[Leave it empty (type it later)]]), [[Delete]] removes the selected one. Click a voice to show it. [[Clone]] makes a copy of the selected voice (text, phrases, words, mouths and their places), placed right after it; [[Delete]] asks before removing a voice.</p>
"""),

("export", "11. Frames per second and export", """
<p>The <b>FPS</b> field (top right) gives the number of frames per second. When you change it, Papagayo offers to
<b>convert the timing</b> (everything stays at the same moment of the sound, recommended) or to keep the frame numbers.</p>
{img:fps_question|Changing the frames per second}
<p>To export, choose the format under the text, then [[Export...]]. <b>xLights</b> reads the .pgo file itself directly.</p>
<p class="tip">For xLights: choose <b>20 FPS</b> for a 50 ms sequence, or <b>40 FPS</b> for a 25 ms sequence.
The mouths then fall exactly on the cells of the sequence.</p>
"""),

("undo", "12. Undo, save, language and shortcuts", """
<p>Everything can be undone with [[Edit]] → [[Undo]] (Ctrl+Z) and redone with Ctrl+Y: text, timing, words, In/Out points,
frames per second. The menu tells what will be undone.</p>
{img:menu_edit|The Edit menu}
<p>[[Save]] (Ctrl+S) saves the project; an asterisk * in the window title shows unsaved changes.</p>
<p>[[File]] → [[Auto-Save Every 5 Minutes]] (on by default): every 5 minutes, a project with unsaved changes is saved by itself; a short message in the status bar, at the bottom of the window, says so. A new project that has never been saved is not touched: save it once with [[Save]].</p>
<h3>The interface language</h3>
<p>[[View]] → [[Interface Language]]: automatic (the language of Windows) or one of the 8 languages.
The change is immediate. Hovering a language shows its name in the current language.
This tutorial follows the interface language.</p>
{img:menu_view|The interface language}
<h3>Keyboard shortcuts</h3>
<table>
<tr><td class="key">Space</td><td class="what">Play / pause</td></tr>
<tr><td class="key">Home / End</td><td class="what">Go to the start / the end</td></tr>
<tr><td class="key">L</td><td class="what">Loop</td></tr>
<tr><td class="key">1 2 3 4</td><td class="what">Playback speed: 1×, ¾×, ½×, ¼×</td></tr>
<tr><td class="key">Z</td><td class="what">Zoom to the selection</td></tr>
<tr><td class="key">Shift+I / Shift+O</td><td class="what">Go to the In / Out point</td></tr>
<tr><td class="key">Ctrl + mouse wheel</td><td class="what">Zoom around the mouse</td></tr>
<tr><td class="key">Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W</td><td class="what">New project / Open / Save / Close</td></tr>
<tr><td class="key">Ctrl+Z / Ctrl+Y</td><td class="what">Undo / Redo</td></tr>
<tr><td class="key">F1</td><td class="what">This tutorial</td></tr>
</table>
"""),
]
