# Matching repeated actions

Use when continuity or a comparison across takes helps the viewer. A clear discontinuity can be preferable when the purpose is to show a change of state.

## Pick the landmark that matters

- **Continue a movement.** Pick a visible pose or feature in the scene. At normal speed, source time for each take is its landmark time plus the signed distance from that landmark on the edit timeline. The incoming shot continues where the outgoing motion left off. Check direction, velocity and nearby poses. Matching the view alone can still leave a jump in a weapon draw.
- **Compare outcomes.** Align a common trigger and retain the same elapsed time and scale. For a latency comparison, aligning the responses would erase the difference being measured. For two viewpoints of an interaction, make the separate takes clear if simultaneity matters.
- **Reveal a reused asset.** If gameplay becomes a menu background, record the actual menu playing that clip. Match an unobscured moving detail at the cut. The menu may start mid-loop, play at another frame rate or crop the source. When timestamps disagree, compare a small region away from the controls, check neighboring frames and match motion direction. If the join fails, show the two views separately.

Input markers are search hints. A first-frame offset can fix a consistent delay. If later landmarks diverge, check for a clock mismatch or a different performance. For a stylized edit, retime around multiple landmarks or choose another take. Keep original timing when reporting how fast the software responds.

## Optional marker example

In this [example shot list](../assets/shot-list.csv), record the file stem in `roll`. Give each take a distinct `mark_in` within that roll. Keep the ordered pairs of seconds and label, including repeated `mark_event` and `mark_out` labels. The two sample theme rows share one file.

```json
{"file":"dialA","marks":[[2.388,"signal"],[4.439,"fire"],[8.688,"end"],[10.426,"dead_print"],[12.477,"fire"],[16.727,"end"]]}
```

To use the snippet on new footage, put a working copy of the CSV beside the `raw` directory. Keep only the rows with matching video files and marker data. Each row names one constant-rate `raw/<roll>.mp4` and its ordered markers in `raw/<roll>.json`. Run this read-only example from the folder containing the CSV. It locates the first event between each take's start and end, so the two `fire` cues in `dialA` stay separate. Confirm timing on the frames themselves.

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
              "frame", round(t*fps))
```

Both sample cues occur 2.051 seconds into their takes. Verify the visible events before using that alignment. A seamless montage makes no claim about the time needed to switch settings.
