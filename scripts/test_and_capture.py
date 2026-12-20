"""Drive mGBA via libretro, recording real video output."""
import ctypes as c
import os
from pathlib import Path
from PIL import Image

core = c.CDLL(os.getenv('MGBA_CORE', '.tools/mgba_libretro.dylib'))
callbacks = []
def bind(name, result, args, fn):
    callback = c.CFUNCTYPE(result, *args)(fn)
    callbacks.append(callback)
    getattr(core, 'retro_set_' + name)(callback)

ptr, uint, size = c.c_void_p, c.c_uint, c.c_size_t
def env(cmd, data):
    if cmd == 10:
        assert c.c_int.from_address(data).value == 2
        return True
    return False

def video(data, w, h, pitch):
    global screen
    if data:
        screen = Image.frombytes('RGB', (w,h), c.string_at(data, pitch*h), 'raw','BGR;16',pitch)

bind('environment',c.c_bool,[uint,ptr],env)
bind('video_refresh',None,[ptr,uint,uint,size],video)
bind('audio_sample',None,[c.c_short]*2,lambda *_: None)
audio = set()
def samples(data, count):
    if len(audio)<100:
        audio.update((c.c_short*(count*2)).from_address(data))
    return count
bind('audio_sample_batch',size,[ptr,size],samples)
bind('input_poll',None,[],lambda: None)
bind('input_state',c.c_short,[uint]*4,lambda port,dev,index,key: int(key in held))
core.retro_init()
rom = Path(os.getenv('TEST_ROM', 'rom/PixelPanic.gba')).read_bytes()
if os.getenv('PANEL_VERSION'):
    assert ('PixelPanic ' + os.environ['PANEL_VERSION']).encode() + b'\0' in rom
assert (sum(rom[160:190])+25)%256 == 0
info = (ptr*4)(None,c.cast(c.c_char_p(rom),ptr),len(rom),None)
core.retro_load_game.restype = c.c_bool
assert core.retro_load_game(info)

def run(key=-1,n=5):
    global held
    held = key if isinstance(key, tuple) else (key,)
    for _ in range(n):
        core.retro_run()

def tap(key):
    run(key)
    run()

def capture(name):
    screen.save(f'screenshots/native/{name}.png')


core.retro_get_memory_data.restype = ptr
def memory():
    return c.string_at(core.retro_get_memory_data(0),8192)
