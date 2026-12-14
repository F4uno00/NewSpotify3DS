"""Decode one signed 16-bit mono utterance from stdin. No recording files."""
from ctypes import CDLL, c_int, c_char_p, c_float, c_void_p
from pathlib import Path
import json
import sys

root = Path(__file__).resolve().parent
models = {"it": "vosk-model-small-it-0.22", "en": "vosk-model-small-en-us-0.15"}
data = sys.stdin.buffer.read(196609)
if not 8192 <= len(data) <= 196608 or len(data) % 2:
    sys.exit(2)
lib = CDLL(str(root / "vosk/libvosk.so"))

def bind(name, result, *args):
    f = getattr(lib, "vosk_" + name)
    f.argtypes = args
    f.restype = result
    return f

bind("set_log_level", None, c_int)(-1)
model = bind("model_new", c_void_p, c_char_p)(bytes(root / models[sys.argv[1]]))
if not model:
    sys.exit(3)
rec = bind("recognizer_new", c_void_p, c_void_p, c_float)(model, 16364)
if not rec:
    sys.exit(4)
if bind("recognizer_accept_waveform", c_int, c_void_p, c_char_p, c_int)(rec, data, len(data)) < 0:
    sys.exit(5)
text = json.loads(bind("recognizer_final_result", c_char_p, c_void_p)(rec))["text"]
sys.stdout.write(text.strip())
