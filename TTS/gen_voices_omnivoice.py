import csv
import os
os.environ["USE_HUB_KERNELS"] = "0"
import numpy as np
import soundfile as sf
import torch
from omnivoice import OmniVoice

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(BASE_DIR, "out")
REF_DIR = os.path.join(BASE_DIR, "refs")
CSV_PATH = os.path.join(BASE_DIR, "lines_norse.csv")
os.makedirs(OUT_DIR, exist_ok=True)

DEFAULT_INSTRUCT = {
    "duellante1": "male, low pitch, middle-aged",
    "duellante2": "male, young adult",
}

device = "cuda:0" if torch.cuda.is_available() else "cpu"
dtype = torch.float16 if device.startswith("cuda") else torch.float32
print("Device:", device)

model = OmniVoice.from_pretrained(
    "k2-fsa/OmniVoice",
    device_map=device,
    dtype=dtype,
    use_kernels=False,
)

with open(CSV_PATH, encoding="utf-8-sig") as f:
    for row in csv.DictReader(f):
        out = os.path.join(OUT_DIR, f"{row['id']}.wav")
        if os.path.exists(out):
            print("skip", out)
            continue

        ref_wav = os.path.join(REF_DIR, f"{row['speaker']}_ref.wav")
        ref_txt_path = os.path.join(REF_DIR, f"{row['speaker']}_ref.txt")

        kwargs = {
            "text": row["text"],
            "num_step": 32,
            "speed": 1.05,
        }

        if os.path.exists(ref_wav):
            kwargs["ref_audio"] = ref_wav
            if os.path.exists(ref_txt_path):
                with open(ref_txt_path, encoding="utf-8") as tf:
                    kwargs["ref_text"] = tf.read().strip()
        else:
            kwargs["instruct"] = DEFAULT_INSTRUCT.get(row["speaker"], "male, low pitch")
            print(f"[i] Reference mancante ({ref_wav}), uso Voice Design: {kwargs['instruct']}")

        audio = model.generate(**kwargs)
        wav = audio[0]
        if isinstance(wav, torch.Tensor):
            wav = wav.detach().cpu().numpy()
        wav = np.asarray(wav).squeeze()

        sf.write(out, wav, 24000)
        if torch.cuda.is_available():
            torch.cuda.empty_cache()
        print("ok ", out)