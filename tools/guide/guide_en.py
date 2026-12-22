from gen import *

STRINGS = dict(
    language="English", guide="User guide", contents="Contents", practical="Practical guide",
    cover_title="User guide",
    cover_sub="Lip-sync a character with a recorded voice and export the animation",
    cover_text="From an audio file and its text to the precise timing of the mouth shapes (visemes) on the timeline.",
    toc_sub="Click a chapter to go to it.",
    toc=[("01", "The Papagayo window"), ("02", "Open a sound or a project"), ("03", "The text and the breakdown"),
         ("04", "Adjust the timing"), ("05", "Correct a word"), ("06", "The personal dictionary"),
         ("07", "Listen"), ("08", "The In / Out selection"), ("09", "Zoom and scroll"),
         ("10", "Several voices"), ("11", "Frames per second and export"),
         ("12", "Undo, save, language and shortcuts"),
         ("13", 'Your own mouth sets')],
    quick_title="Your first project in 5 steps",
    quick=[("Open the sound", "Ctrl+O"), ("Type the text", "One phrase per line"),
           ("Choose the language", "Phonetic breakdown"), ("Synchronize", "Check the words"),
           ("Export", "Format under the text")],
    quick_after="After the automatic synchronization, check the words that were not recognized and adjust them by hand if needed.",
)

PAGES = [
("01", "The Papagayo window", "The main parts of the interface with a project open.", [
    Fig("main_numbered", "The main window with its parts numbered 1 to 12."),
    Legend(("Menus", "[[File]], [[Edit]], [[View]], [[Playback]], [[Help]]."),
           ("Toolbar", "File, playback, zoom and selection."),
           ("Timeline", "Waveform, ruler in frames, phrases (green), words (orange), mouths (pink)."),
           ("Mouth shape", "The one for the frame where the cursor is."),
           ("Mouth set", "Used for the preview."),
           ("Voice name", "The name of the current voice."),
           ("Song overview", "Waveform, red cursor and selection."),
           ("Spoken text", "The text of the current voice."),
           ("Phonetic breakdown", "Breakdown language and the “[[Breakdown]]” button."),
           ("Export", "Format and the “[[Export...]]” button."),
           ("Voice list", "All the voices of the project."),
           ("Frames per second", "The frame rate of the project (FPS).")),
    P('<b>Drag the bars</b> between the waveform and the panels below, and between the panels, to change their sizes. The layout is kept; <b>[[View]] → [[Reset the Layout]]</b> puts it back. The mouth can float in its own window: its button at the top right, or drag its title; bring it back over its place (it turns blue) or double-click its title.'),
]),
("02", "Open a sound or a project", "Start from an audio file or from a saved project.", [
    P("Use <b>[[File]] → [[Open]]</b> (Ctrl+O) or drop a file on the window. Papagayo reads the audio files "
      "<b>WAV, AIFF and MP3</b>, and its own <b>.pgo</b> projects. When you open a song (and not a .pgo), it also "
      "asks for the frame rate and offers to save the new project."),
    H3("Create a new project"),
    Side([Steps("Choose <b>[[File]] → [[New Project...]]</b> (Ctrl+N), then the song.",
                "Give the <b>number of frames per second</b>. Your last choice is offered by default.",
                "Save the project. Papagayo offers to put it next to the song, with the same name.",
                "If you wish, open a <b>lyrics file</b> (.txt, one phrase per line). "
                "The text goes straight into the voice.")],
         Fig("new_fps", "The frames per second dialog."), 54),
    Tip("Tip: choosing the frame rate",
        "For xLights, <b>20 FPS</b> give a 50 ms timing and <b>40 FPS</b> a 25 ms timing. "
        "For film, choose 24 FPS; for video, 25 or 30 FPS."),
    Warn("Cancel", "When you open a song, clicking <b>Cancel</b> in the first dialog opens nothing."),
]),
("02", "Manage the project files", "Recent projects, and finding an audio file that was moved.", [
    Fig("menu_file", "The “[[File]]” menu and the recent projects."),
    Bullets("<b>[[Open Recent]]</b>: the last 10 projects. A project that cannot be found is grayed out; "
            "“[[Clear List]]” empties the list.",
            "<b>[[Open Project Folder]]</b>: opens the file explorer with the .pgo file selected. The same "
            "button is to the right of “[[Save]]” in the toolbar.",
            "<b>[[Close]] (Ctrl+W)</b>: closes the project. If there are changes, Papagayo offers to save them.",
            "<b>At startup</b>, Papagayo offers to open the last project saved. To turn this off: “Don't ask again”, or <b>[[File]] → [[Offer the Last Project at Startup]]</b>."),
    H3("An audio file that was moved or renamed"),
    P("If the audio file is no longer where it was, Papagayo looks for it next to the project, in its subfolders "
      "and in the parent folder. If it finds it, it offers to use it; otherwise, choose it yourself. "
      "Save the project to keep its new location."),
    Fig("relink", "The audio file was found in another folder."),
    Tip("The zoom is remembered", "Each song opens again with the same zoom and at the same place as when it was "
        "last closed. The first time, the whole waveform is shown."),
]),
("03", "The text and the breakdown", "Prepare the text and work out the sequence of mouth shapes.", [
    Steps("Type what the character says in <b>[[Spoken text:]]</b>. Each line becomes a phrase (in green).",
          "Choose the breakdown language under the text. Papagayo at once splits the words into mouth "
          "shapes for that language."),
    Fig("bottom_row", "Breakdown language, “[[Breakdown]]” button and export."),
    H3("The breakdown languages"),
    Side([Defs(("English", "A pronunciation dictionary of more than 100,000 words."),
               ("Français", "Reading rules with liaisons: “les‿amis” adds the sound [z]."),
               ("Español and Italiano", "Reading rules (these languages are read as they are written)."))],
         Fig("voice_languages", "The list of languages."), 78),
    Fig("waveform", "Phrases, words and mouth shapes on the timeline."),
    Warn("Changing the text", "Changing the text does not move what is already placed: only the changed phrases are "
         "worked out again. The <b>[[Breakdown]]</b> button works out the whole voice again; the timing done by hand is then lost."),
]),
("04", "Automatic synchronization", "Papagayo listens to the sound to place the phrases, words and mouth shapes at the right time.", [
    P("Click <b>[[Synchronize With the Sound...]]</b> (next to “[[Breakdown]]” or in the “[[Edit]]” menu). English, "
      "French, Spanish and Italian are supported, following the language of the current voice."),
    Bullets("Before starting, Papagayo warns that the existing timing will be replaced. Turn this warning off in "
            "<b>[[Edit]] → [[Ask Before Synchronizing]]</b>.",
            "The first time a language is used, a speech recognition model is offered for download "
            "(about 40 MB, only once). Without Internet, download it elsewhere and choose <b>[[I Already Have the .zip File...]]</b>.",
            "With an In/Out selection, only the phrases of the selection are synchronized.",
            "Words that were not recognized are placed between their neighbors and circled in red. Check them and move "
            "them if needed; the red goes away as soon as they are moved. <b>Ctrl+Z</b> undoes the whole synchronization."),
    Figs(("autosync_warning", "The warning before synchronizing.", 56),
         ("autosync_result", "The result of the automatic synchronization.", 44)),
    Fig("autosync_waveform", "Words that were not recognized, circled in red."),
    H3("Isolate the voice of a song"),
    P("For better results, use a track of the voice alone. Check <b>Isolate the voice first</b> in the warning, or "
      "<b>[[Isolate the Voice Before Synchronizing]]</b> in “[[Edit]]”. Papagayo removes the music with the free "
      "model of Ultimate Vocal Remover (64 MB, downloaded once)."),
    P("On a DirectX 12 graphics card (NVIDIA, AMD, Intel), this takes from a few seconds to a minute or two; on the "
      "processor alone, several minutes. The window shows the device used and the time left. The voice is kept next "
      "to the song (song (voice).wav), so the isolation is not done again. The project keeps the original song."),
]),
("04", "Adjust the timing by hand", "Drag the phrases, words and mouth shapes to place them exactly on the sound.", [
    P("When the mouse is over a phrase or a word, the part that a click would grab becomes darker."),
    Hover(("hover_start", "Start", "Drag the left edge to adjust the start."),
          ("hover_middle", "Middle", "Drag the middle to move the whole item."),
          ("hover_end", "End", "Drag the right edge to adjust the end.")),
    H3("How things move"),
    Bullets("Moving a phrase also moves its words and mouth shapes; stretching it spreads them out again. "
            "Moving a word takes its mouths along; a mouth moves on its own.",
            "Near the edge of the window, the waveform scrolls by itself while you drag.",
            "A word grabbed in its middle moves whole; grabbed by an edge, that edge stretches. A word of only two frames has no middle: its upper half moves it, its lower half stretches its edges.",
            "While a phrase is held, two thin dark green lines go down from its ends to the bottom of the waveform, "
            "to line it up with the sound.",
            "While you drag, the cursor stays where it is, silent: put it at the right place first, then bring the "
            "word against it.",
            "If In and Out match the edges of the words, stretching the first or last word also changes the selection.",
            "A double-click on a phrase, a word or a mouth plays that part, then brings the cursor back to its start."),
    P('<b>Ctrl</b> while shrinking a phrase by an edge: when the word at that edge is at its smallest, it pushes the next words (silences close, then the words shrink), down to the phrase’s smallest size; the pushed words get a red frame. <b>[[View]] → [[Magnet]]</b> (<b>M</b> key): stretched or moved edges stick to In, Out and the play cursor, and the In and Out points to the edges of the phrases; hold <b>Alt</b> to drag without it.'),
]),
("04", "Lock the phrases", "Confirm the changes and protect the finished timing.", [
    P("After a phrase is moved, Papagayo asks for confirmation. <b>No</b> puts everything back. Turn the question off "
      "with the box at the bottom, or turn it back on in <b>[[Edit]] → [[Ask Before Moving a Phrase]]</b>."),
    Fig("question_phrase", "The confirmation after a phrase is moved or resized."),
    Bullets("Right-click a synchronized or hand-placed phrase → <b>[[Lock This Phrase]]</b>. For In/Out: "
            "<b>[[Lock the Phrases of the Selection]]</b> (Ctrl+L).",
            "<b>[[Unlock the Phrases of the Selection]]</b> (Ctrl+Shift+L) removes the lock. A padlock at the end of a "
            "phrase shows that its items no longer move. The padlocks are saved with the project. A locked phrase is shown in red, green again once unlocked."),
    Warn("Caution", "While a phrase is locked, synchronizing is not possible. <b>[[Unlock All Phrases]]</b> or "
         "<b>[[Breakdown]]</b> removes the padlocks."),
    Sub("05", "Correct a word"),
    P("Right-click a word (in orange) on the timeline."),
    Fig("word_dialog", "The window to correct a word and its mouth shapes."),
    Bullets("Correct the spelling in <b>[[Word:]]</b>: the mouths are worked out again as you type. The word also "
            "changes in the green phrase and in the spoken text, without moving anything.",
            "Change the mouths with the buttons (AI, O, E, U, L, WQ, MBP, FV, etc, rest) or in the box. A button adds "
            "its mouth at the cursor, or replaces the selected mouth.",
            "Check <b>Remember…</b> to keep this pronunciation in your personal dictionary and use it for this word "
            "in every project."),
]),
("06", "The personal dictionary", "Use your own pronunciations again in all your projects.", [
    P("<b>[[Edit]] → [[Personal Dictionary...]]</b> shows your own pronunciations. They come before the automatic "
      "breakdown in every project, for the language given."),
    Fig("dictionary", "The personal dictionary: language, word, mouth shapes and editing buttons."),
    Steps("Add, change or remove words, then click <b>OK</b>.",
          "The buttons under the list add their mouth shape to the <b>[[Mouths]]</b> box of the chosen word, at the "
          "cursor. For a new word, the mouths are suggested at once and can be touched up."),
    Tip("Apply the changes", "The box at the bottom of the window applies the changes to the open project at once."),
]),
("07", "Listen", "Control the playback, its speed and the position of the cursor.", [
    Fig("toolbar_groups", "A — file; B — playback; C — zoom; D — selection (chapter 8)."),
    P("Group A: open, save, open the project folder. Group B: playback controls."),
    Keys([("[[Go to Start]]", "Puts the cursor at the start (Home key)."),
          ("[[Play]]", "From the In point (or the start) to the Out point (or the end)."),
          ("[[Pause]]", "Pauses; the button stays down. Another click goes on from the same place."),
          ("[[Stop]]", "Stops the playback."),
          ("[[Go to End]]", "Puts the cursor at the end (End key)."),
          ("[[Loop Selection]]", "Plays the selection again and again (L); the icon turns green."),
          ("1× / ¾× / ½× / ¼×", "Playback speed; the slowed sound keeps its pitch.")]),
    Side([P("<b>A click on the waveform</b> (outside the phrases, words and mouths) puts the cursor there. Click "
            "“[[Play]]” to start from that place."),
          P("<b>Click and drag</b> to hear the sound under the mouse. When you let go, the cursor goes back to "
            "where you clicked."),
          P("<b>The space bar</b> works like “[[Pause]]”: it pauses, then goes on from where it stopped or from the "
            "click. After “[[Stop]]”, playback starts again from the In point. These commands are also in the "
            "“[[Playback]]” menu.")],
         Fig("menu_playback", "The “[[Playback]]” menu."), 60),
]),
("08", "The In / Out selection", "The ruler at the top of the timeline sets the part you are working on.", [
    Fig("ruler_selection", "A selection on the ruler, between the In and Out points."),
    H3("Make and adjust the selection"),
    Bullets("Drag on the ruler to select a part (in blue). A click sets the In point, Shift+click sets the Out point.",
            "A second click to the right of the In point sets the Out point. Once both points are set, other clicks "
            "no longer change the selection. To start again: right-click → <b>[[Clear Selection]]</b>.",
            "A double-click inside the selection (on the ruler or on the waveform between the blocks) zooms to it.",
            "The ruler shows the frame numbers, starting from 1. <b>[[View]] → [[Ruler in Minutes:Seconds]]</b> "
            "shows the start time of each frame instead.",
            "Drag the small blue flags to adjust In and Out. Playback stays in the selection, and loops if the loop is on."),
    Figs(("menu_ruler", "Right-click on the ruler: set or remove the points, or clear the selection."),
         ("menu_zoomsel", "Right-click on “[[Zoom to Selection]]”: clear the selection.")),
    H3("The D buttons of the toolbar"),
    Cards(("Shift+I / Shift+O", "[[Go to In Point]] / Out."), ("Z", "[[Zoom to Selection]].")),
    Tip("Undo", "All these actions can be undone with <b>Ctrl+Z</b>."),
]),
("09", "Zoom and scroll", "Control the zoom without losing your place on the timeline.", [
    Bullets("C buttons: <b>[[Zoom In]], [[Zoom Out]], [[Normal Zoom]], [[Whole Waveform]]</b> (the whole song in the window).",
            "<b>Ctrl + mouse wheel</b> on the waveform: zoom around the mouse pointer.",
            '<b>Mouse wheel</b> on the waveform: the timeline moves left or right; the cursor stays where it is.',
            "<b>[[Zoom to Selection]] (Z)</b>: the selection fills the window."),
    Fig("overview", "The song overview and the blue frame of the visible part."),
    P("To the right of the voice name, the overview shows the whole waveform, a scale in seconds, the red cursor, the "
      "selection and the blue frame. Drag the frame to move through the song."),
    Sub("10", "Several voices"),
    P("A project can hold several voices, for example a dialog between two characters. Each voice has its name, its "
      "text, its breakdown language and its own timing."),
    Side([P("<b>[[New]]</b> adds a voice and asks for its text: “[[Open a lyrics file (.txt)...]]”, “[[Copy the text "
            "of the voice:]]” (another voice, with its language) or “[[Leave it empty (type it later)]]”."),
          P("Click a voice to show it."),
          P("<b>[[Clone]]</b> copies the selected voice (text, phrases, words, mouths and their places) and puts the "
            "copy right after it."),
          P("<b>[[Delete]]</b> removes the selected voice, after confirmation.")],
         Fig("voices", "The voice list and its buttons."), 57),
]),
("11", "Frames per second and export", "Set the frame rate and send the data to the animation software.", [
    P("The <b>FPS</b> box (top right) gives the number of frames per second. If you change it, Papagayo offers to "
      "convert the timing (everything stays at the same moment of the sound, recommended) or to keep the frame numbers."),
    Fig("fps_question", "Changing the number of frames per second."),
    P("To export, choose the format under the text and click <b>[[Export...]]</b>. xLights reads the .pgo file "
      "itself directly."),
    Cards(("20 FPS", "xLights: 50 ms timing."), ("40 FPS", "xLights: 25 ms timing.")),
    P("With these settings, the mouth shapes fall exactly on the cells of the xLights sequence."),
    Sub("12", "Undo and save"),
    Side([P("<b>[[Edit]] → [[Undo]] (Ctrl+Z)</b> and <b>Ctrl+Y</b>: undo or redo the text, the timing, the words, "
            "the In/Out points and the frame rate. The menu says which action will be undone."),
          P("<b>[[Save]] (Ctrl+S)</b> saves the project. An asterisk (*) in the title shows unsaved changes."),
          P("<b>[[File]] → [[Auto-Save Every 5 Minutes]]</b> (on by default) saves the changes every 5 minutes. "
            "A message appears in the status bar at the bottom of the window.")],
         Fig("menu_edit", "The “[[Edit]]” menu."), 60),
    Warn("First save", "Auto-save does not apply to a new project that was never saved. Save it a first time "
         "with <b>[[Save]]</b>."),
]),
("12", "Language and keyboard shortcuts", "Set up the interface and reach the commands quickly.", [
    P("<b>[[View]] → [[Interface Language]]</b>: automatic (the language of Windows) or one of the eight languages. "
      "The change is immediate. When the mouse is over a language, its name is shown in the current language. "
      "This guide follows the language of the interface."),
    P('<b>[[View]] → [[Theme]]</b>: [[Automatic (like Windows)]], [[Light]] or [[Dark]]. The change is immediate and kept.'),
    P('<b>[[Help]] → [[Check for Updates...]]</b>: Papagayo looks on GitHub for a new version. It also does it by itself at startup, once a day, showing nothing if it is up to date or offline; untick <b>[[Help]] → [[Check for Updates at Startup]]</b> to stop it. If a newer version exists, <b>[[Download]]</b> opens its page in the browser; <b>[[Skip This Version]]</b> no longer offers it.'),
    Fig("menu_view", "The menu to choose the interface language."),
    H3("Keyboard shortcuts"),
    Keys([("Space", "Play / pause"), ("Home / End", "Go to the start / the end"), ("L", "Loop"),
          ('← / → (Shift: 1 s)', 'Previous / next frame, with its sound'), ("1 / 2 / 3 / 4", "Speed: 1×, ¾×, ½×, ¼×"), ("Z", "Zoom to the selection"),
          ("Shift+I / Shift+O", "Go to the In / Out point"), ("Ctrl + mouse wheel", "Zoom around the mouse pointer"),
          ("Ctrl+N / Ctrl+O / Ctrl+S / Ctrl+W", "New project / open / save / close"),
          ("Ctrl+Z / Ctrl+Y", "Undo / redo"), ("F1", "This guide")],
         head=("Keys", "Action"), col=33),
]),
("13", 'Your own mouth sets', 'Show your own drawings of the mouth while you place the timing.', [
    P('At the top of the voice list, choose the mouth set shown for the frame of the cursor. Besides the four sets of Papagayo, you can add your own. The mouths are only a <b>preview</b>: the export holds the names of the mouth shapes, and the final look comes from the animation software (in xLights, the face model).'),
    Fig("mouth_shapes", 'The 10 mouth shapes (here the “Preston Blair” set).'),
    Steps('<b>[[View]] → [[Mouth Sets]] → [[Create a Mouth Set Template...]]</b>: a folder with the 10 pictures of “[[Mouth 1]]” and a guide.',
          'Replace each picture with your drawing, <b>keeping its name</b> (PNG or JPG, all the same size, square if possible).',
          'Rename the folder with the name of your set.',
          '<b>[[View]] → [[Mouth Sets]] → [[Add a Mouth Set...]]</b>, then choose the folder. The set appears in the list and is kept for next time.'),
    Keys2([('AI', 'A, short I (cat, hut, hide, it)'),
          ('E', 'E, EE (bed, ate, eat)'),
          ('O', 'O (ought, go, cow)'),
          ('U', 'OO (hood, two)'),
          ('WQ', 'W (we, toy)'),
          ('MBP', 'M, B, P: lips closed'),
          ('FV', 'F, V: upper teeth on the lip'),
          ('L', 'L: tongue behind the teeth'),
          ('etc', 'the other consonants'),
          ('rest', 'mouth at rest')],
         head=('Picture', 'Sounds'), col=24),
    Warn('Missing pictures', 'A folder without one of the 10 pictures is refused, and the missing names are shown. The pictures stay in your folder: a redrawn picture is read again at the next start. A right-click on the mouth opens the same menu.'),
]),
]
