from pathlib import Path
from urllib.request import urlretrieve

MODEL_URL = (
    "https://storage.googleapis.com/mediapipe-models/face_landmarker/"
    "face_landmarker/float16/1/face_landmarker.task"
)
ROOT = Path(__file__).resolve().parents[2]
MODEL_PATH = ROOT / "models" / "face_landmarker.task"

def main():
    MODEL_PATH.parent.mkdir(parents=True, exist_ok=True)
    if MODEL_PATH.exists() and MODEL_PATH.stat().st_size > 1_000_000:
        print(f"Model already exists: {MODEL_PATH}")
        return
    print("Downloading official MediaPipe Face Landmarker model...")
    urlretrieve(MODEL_URL, MODEL_PATH)
    if not MODEL_PATH.exists() or MODEL_PATH.stat().st_size < 1_000_000:
        raise RuntimeError("Model download appears incomplete.")
    print(f"Saved model: {MODEL_PATH} ({MODEL_PATH.stat().st_size:,} bytes)")

if __name__ == "__main__":
    main()
