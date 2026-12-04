"""Remove non-feedback code accidentally moved into skeeto_hit_feedback.cpp."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HF = ROOT / "src/skeeto/core/skeeto_hit_feedback.cpp"
RT = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"

def main() -> None:
    hf = HF.read_text(encoding="utf-8")
    rt = RT.read_text(encoding="utf-8")
    trace_inc = '#include "skeeto_trace_types.h"\n'
    a = hf.index(trace_inc)
    b = hf.index("static bool TryCiHitTrace")
    restore = hf[a:b]
    hf2 = hf[:a] + hf[b:]
    hf2 = hf2.replace("HitHitFeedbackCi", "HitFeedbackCi")
    HF.write_text(hf2, encoding="utf-8")
    marker = "// Corpse filter for gun-hit."
    if marker not in rt:
        raise SystemExit(f"missing marker {marker}")
    if "SpotlightClampedOffset" not in rt:
        RT.write_text(rt.replace(marker, "\n" + restore + "\n" + marker, 1), encoding="utf-8")
    print("wave_f5_trim_hf: ok")

if __name__ == "__main__":
    main()