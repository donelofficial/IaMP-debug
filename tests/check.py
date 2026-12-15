"""Validate the game-specific data layout and the isolated battle log."""
import argparse, hashlib, pathlib
import pefile

if not __debug__:
    raise SystemExit("Run without -O so validation is enabled")
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--game", type=pathlib.Path, action="append", default=[],
                    help="Optional path to th075.exe, repeat for more copies")
parser.add_argument("--installed", action="store_true", help="Compare installed DLLs with dist")
args=parser.parse_args()
if args.installed and not args.game:
    parser.error("--installed requires --game")
root=pathlib.Path(__file__).resolve().parents[1]
dll=root/"dist/d3d8.dll"
renderer=pefile.PE(str(dll))
assert renderer.FILE_HEADER.Machine==0x14c
assert [e.name for e in renderer.DIRECTORY_ENTRY_EXPORT.symbols]==[b"Direct3DCreate8"]
digest=hashlib.sha256(dll.read_bytes()).hexdigest()
for game in args.game:
    assert hashlib.sha256(game.read_bytes()).hexdigest()=="bd441e99075436e8dcad26f86ffcf5e6aac4f58b0ed3ee7442e4cb39d8e22c98"
    pe=pefile.PE(str(game))
    assert [s.name for lib in pe.DIRECTORY_ENTRY_IMPORT if lib.dll.lower()==b'd3d8.dll'
            for s in lib.imports]==[b"Direct3DCreate8"]
    for va,method in ((0x658310,0x43a7a0),(0x658338,0x43b1b0),(0x65833c,0x43d9d0)):
        assert pe.get_dword_at_rva(va-0x400000)==method
    for va in (0x6579a8,0x6579b4):
        assert pe.get_data(va-0x400000,10)==b'score.dat\0'
    installed=game.with_name("d3d8.dll")
    if args.installed:
        assert hashlib.sha256(installed.read_bytes()).hexdigest()==digest
    print(game.parent.name,"OK")
lines=(root/"tests/battle.trace").read_text(encoding="ascii").splitlines()
frames={int(n):list(map(int,values)) for label,n,*values in
        (line.split() for line in lines) if label=="probe"}
assert all(frames[i][0]==frames[2][0] for i in range(2,25))
assert frames[25][0]==frames[27][0]==frames[2][0]+1
assert frames[28][0]==frames[2][0]+2
assert frames[2][2]==4700 and frames[7][2]==10000
assert frames[90][2:]==[10000,4000,1000,900]
assert lines[-1].startswith("finish ") and lines[-1].endswith(" 9 10000 5000")
print("Pause, frame step, refill and phase transition OK",digest)
