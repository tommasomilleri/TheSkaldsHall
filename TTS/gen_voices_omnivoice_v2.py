import csv
import inspect
import os
import numpy as np
import soundfile as sf
import torch

os.environ["USE_HUB_KERNELS"] = "0"
from omnivoice import OmniVoice

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(BASE_DIR, "out_v2")
REF_DIR = os.path.join(BASE_DIR, "refs")
CSV_PATH = os.path.join(BASE_DIR, "lines_norse_v2.csv")

device = "cuda:0" if torch.cuda.is_available() else "cpu"
dtype = torch.float16 if device.startswith("cuda") else torch.float32
print("Device:", device)

try:
    model = OmniVoice.from_pretrained("k2-fsa/OmniVoice", device_map=device, dtype=dtype, use_kernels=False)
except TypeError:
    model = OmniVoice.from_pretrained("k2-fsa/OmniVoice", device_map=device, dtype=dtype)

gen_params = inspect.signature(model.generate).parameters
lang_key = next((k for k in ("language", "lang", "language_id") if k in gen_params), None)
print("Language param rilevato:", lang_key)

prompt_cache = {}
def get_speaker_kwargs(speaker):
    ref_wav = os.path.join(REF_DIR, f"{speaker}_ref_v2.wav")
    ref_txt = os.path.join(REF_DIR, f"{speaker}_ref_v2.txt")
    txt_val = None
    if os.path.exists(ref_txt):
        with open(ref_txt, encoding="utf-8") as tf:
            txt_val = tf.read().strip() or None

    if speaker not in prompt_cache:
        if hasattr(model, "create_voice_clone_prompt") and "voice_clone_prompt" in gen_params:
            p_kw = {"ref_audio": ref_wav}
            if txt_val:
                p_kw["ref_text"] = txt_val
            prompt_cache[speaker] = {"voice_clone_prompt": model.create_voice_clone_prompt(**p_kw)}
        else:
            d = {"ref_audio": ref_wav}
            if txt_val:
                d["ref_text"] = txt_val
            prompt_cache[speaker] = d
    return prompt_cache[speaker]

with open(CSV_PATH, encoding="utf-8-sig") as f:
    for row in csv.DictReader(f):
        grp_dir = os.path.join(OUT_DIR, row["group"])
        os.makedirs(grp_dir, exist_ok=True)
        out = os.path.join(grp_dir, f"{row['id']}.wav")
        if os.path.exists(out):
            print("skip", out)
            continue

        kwargs = {
            "text": row["text"],
            "num_step": 32,
            "speed": float(row["speed"]),
            **get_speaker_kwargs(row["speaker"]),
        }
        if lang_key:
            kwargs[lang_key] = "is"

        best_wav = None
        for attempt in range(1, 4):
            audio = model.generate(**kwargs)
            wav = audio[0]
            if isinstance(wav, torch.Tensor):
                wav = wav.detach().cpu().numpy()
            wav = np.asarray(wav, dtype=np.float32).squeeze()

            dur = len(wav) / 24000.0
            rms = float(np.sqrt(np.mean(wav ** 2))) if len(wav) else 0.0
            best_wav = wav
            if 0.35 <= dur <= 4.5 and rms >= 0.008:
                break
            print(f"  [retry {attempt}] {row['id']} anomalo (dur={dur:.2f}s, rms={rms:.4f})")

        sf.write(out, best_wav, 24000)
        if torch.cuda.is_available():
            torch.cuda.empty_cache()
        print(f"ok  {row['group']}/{row['id']}.wav ({len(best_wav)/24000:.2f}s)")