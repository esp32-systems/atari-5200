#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Finds the 5200's ROM in a zip file or a directory, whatever they are called.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <zip file or directory> [directory]
#
#       The second is build/roms/atari-5200 if not given, where the PC's emulator looks as well as in
#       /systems/roms/atari-5200 on its storage. "control.py roms" sends them from there to the SD card. They are
#       known by their SHA-256. Any that aren't there are listed. See documents/roms.md.
#
import hashlib,os,sys,zipfile

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../build/roms/atari-5200")
MOST = 65536                                                                    # Bigger files aren't looked at
ROMS = {                                                                        # Their SHA-256s
    "06b250f18983d058c0f156ce7ee88ae48b6eaf11e6f10f21dccf6ac7ffb6a6af":"co19156.u8",
    "e6ffcda0c9178f24c34f3751619203bba9b0789e5a5dc7f3814bd0f57937c817":"co19156a.a8",
}

def Files(source):
    if os.path.isdir(source):
        for directory,_,names in os.walk(source):
            for name in names:
                path = os.path.join(directory,name)
                if os.path.isfile(path) and os.path.getsize(path) <= MOST: yield open(path,"rb").read()
    else:
        with zipfile.ZipFile(source) as z:
            for i in z.infolist():
                if i.file_size <= MOST: yield z.read(i)

if len(sys.argv) < 2: sys.exit("getroms.py <zip file or directory> [directory]")
target = sys.argv[2] if len(sys.argv) > 2 else TARGET
os.makedirs(target,exist_ok = True)
found = set()
for data in Files(sys.argv[1]):
    name = ROMS.get(hashlib.sha256(data).hexdigest())
    if name is None: continue
    with open(os.path.join(target,name),"wb") as f: f.write(data)
    found.add(name)
for name in sorted(set(ROMS.values()) - found): print(name,"isn't there")
print("{0} of {1} ROMs, in {2}".format(len(found),len(ROMS),target))
sys.exit(len(found) == 0)                                                       # Either will do
