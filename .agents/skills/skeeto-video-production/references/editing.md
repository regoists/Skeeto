# From takes to a film

## Attention and rhythm

Cut around what a viewer can perceive. Watch the rough cut at speed. Where did you look? What changed while you were looking elsewhere? Use [the lesson test](tutorials.md) for teaching or [the film test](direction.md) for a trailer. Different work deserves its own test.

- **The best action vanishes in the cut.** Find the first readable cue, the action and its consequence in the source. A tongue-cut prompt, the blade and the success message may each need a different amount of screen time. Trim dead travel or a repeat before sacrificing the consequence. If the shot ends too early, look for another take.
- **Lots of variety feels monotonous.** Watch a strip of frames from across the piece, then play it with sound. Does every reveal use the same distance, density, duration or accent? Try varying the viewer's experience of time. Hold something worth exploring, compress familiar motion or let the audience anticipate an event. Keep a steady pattern where it helps direct comparison.
- **A transition steals the reveal.** Try a plain cut at the point of action. If a more expressive cut earns its place, protect the actual in-game animation and the eye's landing point. See [matching repeated actions](matched-cuts.md) when bridging separate takes.

## Picture and typography

When a detail is hard to read, locate it in the original frame. A centered push can send a corner HUD out of frame. Anchor the crop to the relevant edge and look through the entire move, including pop-outs and the return to play. For a corner at top right, a zoom factor `z` on a `W × H` source gives a crop of `W/z × H/z` starting at `(W - W/z, 0)`. If a vertical crop separates cause and effect, try a different composition using the actual views. Keep editorial enlargements distinct from the game's layout.

Design type and movement over representative footage. Test the real Chinese glyphs, contrast and line breaks against the busiest frames. Let the viewer read and then find the action. A label can disappear just as the game supplies its own answer. Try reading the copy aloud. Replace generic praise with a specific action, result or something a player might say. Silence and unlabelled pictures are available too.

Match exposure, speed, crop and elapsed time when they affect a comparison. Explain uncontrolled differences. Changing both flash and shake cannot establish a brightness curve. Disclose staging or retiming that changes how a viewer would interpret the result.

## Sound

Decide what should be heard in the foreground at each important moment. A cut can happen in the ear before it happens on screen. Audition a busy section with one layer removed. A quiet change in perspective may sell a pause better than another impact. Keep room tone where it helps continuity. For speech, check pronunciation and intelligibility on small speakers.

Use original or authorized audio. Keep gameplay, voice, music and added effects separable where useful. Align designed hits by the audible transient. Keep real gameplay timing and relative level intact when demonstrating a sound. A cinematic replacement cannot establish how the feature sounds.

Check a visible event near both ends of a roll. A fixed offset needs one correction. Drift needs a clock or sample-rate fix. Check whether the recorder already applied the offset recorded in a sidecar. Listen across cuts for doubled attacks or abruptly cut tails. Measure integrated loudness and true peak on the encoded mix, then listen through the largest changes in intensity.

## Finish and review

Use presentation timestamps for variable-rate sources. For constant-rate edits use the actual frame rate, quantize absolute endpoints once and keep the out frame exclusive. Inspect both sides of fast cuts. Keep native sources and an editable timeline. Rendering a changed section separately can speed up revisions. Check the join with neighboring sections for picture and sound continuity.

Match color and format to source and destination. Correct the transform before tagging, especially for HDR. A 4:4:4 intermediate can help small colored type. Check the final subsampled result for fine strokes and fringes. One SDR option is H.264 4:2:0, BT.709, 48 kHz stereo AAC and MP4 fast start.

Check the revised range during iteration. For a finished master, set `$film` to the actual export in PowerShell. The example expects picture and sound so a missing mix fails the check. For an intentionally video-only export, confirm that ffprobe lists no audio stream and omit `-map 0:a:0`.

```powershell
ffprobe -v error -show_entries 'format=duration:stream=codec_name,width,height,pix_fmt,color_range,color_space,color_transfer,color_primaries,avg_frame_rate,nb_frames,sample_rate,channels,duration:chapter=start_time,end_time:chapter_tags=title' -of json "$film"
ffmpeg -v error -xerror -i "$film" -map 0:v:0 -map 0:a:0 -f null NUL
```

Watch the export with sound at normal speed, including the opening and ending. Check the hardest passage at audience size. If the destination starts muted, try the opening that way too. Inspect cut boundaries, edges and menu changes at full resolution for fleeting debug text, private details, clipped interface elements or stale captions. A contact sheet helps locate trouble but can miss a single bad frame. After a timing change, recheck affected chapter jumps, subtitles and any teaser or posting timestamps.

## Leave a usable edit

Open the deliverables from their final folder. For a re-editable project, keep source paths portable, identify the editing tool or scripted timeline and test a representative rebuild. Note time zero, frame rate, baked-in titles and audio. Keep raw footage containing private information out of public packages.

If supplying stems, align each to the same start and duration. State whether they include master processing. For stems meant to reproduce the mix, sum them at unity and compare with the lossless master. Combine silent picture with **either** the full mix **or** those stems. Layering both doubles the sound.

For requested extras, test the cover at feed size with space for the duration badge. Recompose for each aspect ratio. Give a teaser a reason to watch on its own. Follow the user's existing editing workflow.
