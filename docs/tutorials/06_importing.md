# 6. Importing your own pictures, sounds and models

The import pipeline (`ds/kit/nrimport.js`) takes pictures, 144x16 hero sheets (9 poses), 64x64 face wraps, WAV sounds, MIDI and OBJ models. Each import keeps your original file next to the converted result and lists every change it made as a plain sentence, so you can re-convert with other settings. Files over 2 MB keep name, size and a hash and say so.

Where the buttons are (checked by opening each tab in the studio):
- **Paint studio**: "Import a PNG (cut to this console's colours)".
- **3D sprite builder**: "Import model JSON" and two "Upload" buttons.
- **Music**: "Import MIDI...".
- **Sounds**: an "Import..." button on each sound.
- **Asset library**: "Import your own skylines / land / buildings / objects art...".

Steps: press the import button, pick the file, read the warnings, accept.
