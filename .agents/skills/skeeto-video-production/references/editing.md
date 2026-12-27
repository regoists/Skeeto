# From takes to a film

## Let the player see the change

Open on the strongest recognizable action. A sequence of the same turn across several interfaces can introduce the range in seconds. Then keep one complete action long enough to see what triggers the effect, where to look and how to enable it. Group the rest by what a player is doing, such as choosing a theme, fighting, helping a teammate and checking the result. Use chapters when a viewer might want to jump back to a menu.

- Establish the whole frame before pushing into a health number or menu entry. Source close-ups from those same frames. Keep the pointer, selected row and outcome visible. Check a phone-size preview with subtitles on. Shift the caption or change the framing if the player's own HUD competes with it.
- Use the weapon, a mouse gesture, a change of light or a sound to motivate a cut. Give a signature animation time to finish. Keep promotional type out of the way of the interface. A label taken from the game and one short observation usually suffice.
- Keep comparison footage at the same exposure, speed, crop and elapsed time. If two controls change, name both or record another take. For example, the 2.3 propane shot changed flash **and** shake. It cannot establish a brightness curve. Call out local-server conditions, staged outcomes, freeze frames and post-added cues where they affect interpretation.
- A teaser can carry its own single idea. Choose an opening that works without sound and a closing composition that also works on a cover. Take the cover from the actual footage. Recompose type for each aspect ratio instead of blindly cropping.

## Match a movement across HUDs

Put a copy of [shot-list.csv](../assets/shot-list.csv) beside the `raw` directory. Each row names one constant-rate `raw/<roll>.mp4` and its [ordered markers](recording.md) in `raw/<roll>.json`. Run this read-only example from the folder containing the CSV. It locates the first event between each take's start and end, so the two `fire` cues in `dialA` stay separate. Confirm timing on the frames themselves.

```python
import csv, json, subprocess
from fractions import Fraction
from functools import cache
from pathlib import Path

@cache
def roll(name):
    base = Path("raw") / name
    rate = subprocess.check_output([
        "ffprobe", "-v", "error", "-select_streams", "v:0",
        "-show_entries", "stream=avg_frame_rate", "-of", "csv=p=0",
        str(base) + ".mp4"
    ], text=True).strip()
    marks = json.loads(Path(str(base) + ".json").read_text(encoding="utf-8"))["marks"]
    return Fraction(rate), marks

with open("shot-list.csv", encoding="utf-8-sig", newline="") as sheet:
    for row in csv.DictReader(sheet):
        fps, marks = roll(row["roll"])
        labels = [label for _, label in marks]
        start = labels.index(row["mark_in"])
        end = labels.index(row["mark_out"], start + 1)
        cue = labels.index(row["mark_event"], start + 1, end)
        t = marks[cue][0]
        print(row["shot"], "delay", round(t - marks[start][0], 3),
              "frame", round(t*fps), "at +0.15s", round((t+.15)*fps))
```

- **Match cut.** In the two sample takes, the fire cue falls 2.051 seconds after each action begins. For the 2.3 opening, slice `j` starts at `origin[j] + 1.15 + j × 0.5` seconds and runs for 0.5 seconds. The next design enters **later in the movement**, keeping the motion continuous. At 60 fps that is 30 frames per slice. If the burst or pan varies, align visible landmarks or choose another take. This montage says nothing about menu switching latency.
- **Side by side.** The two running shots mark the hit at 3.988 and 3.971 seconds. At 60 fps the cues land near zero-based frames 239 and 238. A comparison nine frames later uses frames 248 and 247. The 2.3 cut froze those readings for 132 extra frames. Check the same health drop on both sides. Never transfer these offsets to another take.
- **Timing.** Use presentation timestamps for variable-rate footage. For constant-rate footage quantize against the actual frame rate once, use inclusive in and exclusive out, and compute durations from absolute endpoints. Verify the first visible frame on both sides of important cuts. An input cue may precede the response by several frames.

## Mix and master

Anchor sync with a visible action near the start and end of a roll. Correct a fixed offset once. Drift needs a clock or sample-rate fix. A sidecar can describe a correction already baked into a WAV. Check before applying it. Keep a clean game stem and a separate music stem. Let a shot, menu change or teammate response breathe, duck music under key sounds and avoid a second burst on the next cut. Use original or authorized audio. Keep a record of any effects added in post.

Keep an editable timeline and native-resolution source. A proven SDR delivery from the 2.3 film used H.264 4:2:0, BT.709, 48 kHz stereo AAC and MP4 fast start. Match the source and target, especially for HDR. Correct the actual color transform before tagging it. A 4:4:4 intermediate helps small colored type, but some editors require proxies. Inspect the final 4:2:0 export for damage to fine strokes.

In PowerShell, set `$film` to the exported MP4. Probe the actual file and decode the intended picture and sound streams. For quick iterations, test the edited range first. Run the whole pass once on delivery.

```powershell
ffprobe -v error -show_entries 'format=duration:stream=codec_name,width,height,pix_fmt,color_space,avg_frame_rate,nb_frames,sample_rate,channels,duration:chapter=start_time,end_time:chapter_tags=title' -of json "$film"
ffmpeg -v error -xerror -i "$film" -map 0:v:0 -map 0:a:0 -f null NUL
```

Watch the exported film with sound at normal speed. Check HUD legibility, chapter jumps, transitions, first and last frames, and any private details. Compare the delivered shots with the original list. Clearly distinguish playable footage, montage, a static catalog and changes documented only in notes.

## Leave a usable edit

For a full production, keep the master alongside the requested covers, teaser or posting copy. Put the edit, raw rolls, markers, credits and a short rebuild note together. Record frame rate and time zero. Use relative source paths. Open the result from the delivery folder. Test a representative re-render when delivering a scripted edit.

With aligned stems the recipient can combine silent picture and full mix, **or** silent picture, game and music. Combining the full mix with the stems doubles the sound. State whether the picture already has titles and where to find the uncaptioned originals. A script-based timeline should be identified as such. Preserve the user's existing editing workflow.
