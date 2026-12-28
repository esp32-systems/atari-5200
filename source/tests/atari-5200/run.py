# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Check the memory map, the cartridges' kinds, the keypad, sticks and buttons
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py              Its programs are here, and assembled by assembler.py. It needs the console's ROM.
#       python3 run.py <directory>  Then run every cartridge there too, and see that each draws something.
#
#       A test's cartridge is made of 4K banks. Each begins with its number, and has the same program and start at its end, so it
#       runs whichever is at $B000. $BFFD is $FF, so that the ROM starts it at once, with no title.
#
# *******************************************************************************************
# *******************************************************************************************

import glob,io,os,socket,struct,subprocess,sys,tempfile,time,zipfile
from assembler import Assemble

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.join(HERE,"../../../build/atari-5200")
PORT = 6716
wrong = 0

def Check(name,ok,why = ""):
    global wrong
    wrong += not ok
    print("{0:<72} {1} {2}".format(name,"ok" if ok else "WRONG","" if ok else why))

def Cartridge(source,banks = 8,at = 0xBC00):
    """A program ends in a loop, and has VBI's count at $80 if it turns NMIs on. frame waits for one."""
    code = Assemble("start: sei : cld : ldx #$ff : txs : lda #0 : sta $80 : lda #<nmi : sta $202 : lda #>nmi : sta $203 : lda #$40 : sta $d40e\n" +
                    source + "\nstop: jmp stop\nframe: pha : lda $80\nsame: cmp $80 : beq same : pla : rts\nnmi: inc $80 : rti",at)
    assert len(code) < 0x3C0
    return b"".join(bytes([ n ]) + bytes(0xBFF) + code.ljust(0x3E8,b"\0") + bytes(21) + b"\xff" + struct.pack("<H",at) for n in range(banks))

def Car(kind,data): return b"CART" + struct.pack(">II",kind,sum(data) & 0xFFFFFFFF) + bytes(4) + data

def Run(work,cartridge,*options,frames = 30,name = "t.a52"):
    with open(os.path.join(work,name),"wb") as f: f.write(cartridge)
    dump = os.path.join(work,"dump")
    p = subprocess.run([ PROGRAM,"-storage",work,"-headless","-speed","0","-frames",str(frames),"-start","/" + name,"-dump",dump,*options ],
                       check = True,stdout = subprocess.PIPE,stderr = subprocess.STDOUT)
    memory = open(dump,"rb").read()
    return memory,p.stdout.decode("utf-8","replace")

def Is(name,got,wanted): Check(name,list(got) == list(wanted),"{0}, not {1}".format(list(got),list(wanted)))

# *******************************************************************************************
#
#                                  The memory, and cartridges
#
# *******************************************************************************************

LOOK = "\n".join("lda ${0:x}000 : sta ${1:x}".format(4 + i,0x300 + i) for i in range(8))    # The bank in each 4K

def Kinds(work):
    kinds = (                                                                               # Its .car number, 4Ks, and where each is
        ("4K",20,1,[ 255,255,255,255,0,0,0,0 ]),("8K",19,2,[ 255,255,255,255,0,1,0,1 ]),("16K, one chip",16,4,[ 255,255,255,255,0,1,2,3 ]),
        ("16K, two chips",6,4,[ 0,1,0,1,2,3,2,3 ]),("32K",4,8,range(8)),("Bounty Bob",7,10,[ 0,4,0,0,8,9,8,9 ]),
        ("Bounty Bob, the 8K first",159,10,[ 2,6,0,0,0,1,0,1 ]),("Super Cart, 64K",71,16,range(8,16)),("Super Cart, 512K",74,128,range(120,128)))
    for name,number,banks,wanted in kinds:
        data = Cartridge(LOOK,banks)
        got = list(Run(work,Car(number,data),name = "t.car")[0][0x300:0x308])
        if "Bounty" in name: got[2:4] = [ 0,0 ]                                             # (Nothing is said of what is at $6000.)
        Is(name,got,wanted)
        if number not in (6,16):
            plain = list(Run(work,data)[0][0x300:0x308])
            if "Bounty" in name: plain[2:4] = [ 0,0 ]
            Check("    and the same without a header",plain == list(wanted),str(plain)) if number != 159 else None

    code = "lda $4ff8 : lda $4000 : sta $300 : lda $5000 : sta $301 : lda $5ff9 : lda $5000 : sta $302 : sta $4ff7 : lda $4000 : sta $303"
    Is("Bounty Bob's banks : 2 4, then the other's 3 by itself, then 1 by a write",Run(work,Cartridge(code,10))[0][0x300:0x304],[ 2,4,7,1 ])
    #
    #      The program goes from one bank to the next, as each has it at the same place.
    #
    code = "lda $bfc0 : lda $4000 : sta $300 : lda $bfd4 : lda $4000 : sta $301 : lda $bfc8 : lda $4000 : sta $302 : lda $bfd0 : lda $4000 : sta $303 : lda $bfe0 : lda $4000 : sta $304"
    Is("Super Cart's : $BFC0 is 3, $BFD4 1, $BFC8 9, $BFD0 8, $BFE0 15",Run(work,Cartridge(code,128))[0][0x300:0x305],[ 24,8,72,64,120 ])

    two = bytearray(Cartridge("",4));one = bytearray(two)
    for i in range(20):                                                                     # Routines, and calls to them
        for d,base in ((two,0x4000),(one,0x8000)):
            d[0x100 + i * 8:0x108 + i * 8] = bytes([ 0x20 ]) + struct.pack("<H",base + 0x400 + i * 4) + bytes(5)
            d[0x3FF + i * 4] = 0x60
    Check("16K with no header : which kind, by its code","two chips" in Run(work,bytes(two))[1] and "one chip" in Run(work,bytes(one))[1])
    Check("    and by -kind","two chips" in Run(work,bytes(two))[1] and Run(work,Cartridge(LOOK,4),"-kind","two")[0][0x300:0x302] == bytes([ 0,1 ]))
    f = io.BytesIO()
    with zipfile.ZipFile(f,"w",zipfile.ZIP_DEFLATED) as z: z.writestr("read me.txt","no");z.writestr("games/one.a52",Cartridge(LOOK,8))
    Is("One in a ZIP",Run(work,f.getvalue(),name = "t.zip")[0][0x300:0x308],range(8))

def Map(work):
    m = Run(work,Cartridge("""
        lda $4000 : sta $300 : lda #$55 : sta $4000 : lda $4000 : sta $301
        lda $f123 : sta $302 : lda $f923 : sta $303 : lda #1 : sta $f923 : lda $f923 : sta $304
        lda #$a5 : sta $3fff : lda $3fff : sta $305
        lda #$22 : sta $d400 : ldx $d40b
    wait: lda $d4fb : cmp #130 : bne wait : sta $306
        lda $c014 : sta $307 : lda $cff4 : sta $308
        lda #2 : sta $e80f : lda #$ff : sta $e80e : lda $effe : sta $309 : lda $e00e : sta $30a : lda $d50b : sta $30b
        ldx #0 : ldy #0
    line: lda $d40b : beq line
    most: lda $d40b : beq done : cmp $30c : bcc most : sta $30c : jmp most
    done: """))[0]
    Check("ROM can't be written to, and the console's is there twice",m[0x300] == m[0x301] and m[0x302] == m[0x303] == m[0x304])
    Check("RAM goes up to $3FFF",m[0x305] == 0xA5 and m[0x3FFF] == 0xA5)
    Check("ANTIC, the GTIA (NTSC) and POKEY, and where else they are seen",m[0x306] == 130 and m[0x307] == m[0x308] == 0x0F and m[0x309] != 0xFF - 0xFF)
    Is("Nothing is at $E000 or $D500",m[0x30A:0x30C],[ 255,255 ])
    Check("A frame is 262 lines",m[0x30C] == 130)

# *******************************************************************************************
#
#                                        The controllers
#
# *******************************************************************************************

#
#       The keypad's code and SKSTAT are kept when there is an interrupt, and how many there have been.
#
KEYS = """
    lda #<key : sta $200 : lda #>key : sta $201 : lda #2 : sta $e80f : lda #{0} : sta $c01f
    lda #$c0 : sta $e80e : cli : jmp stop
key: pha : lda $e80e : sta $300 : lda $e809 : sta $301 : lda $e80f : sta $302 : lda #0 : sta $e80e : lda #$c0 : sta $e80e : inc $303 : pla : rti"""

def Keypad(work):
    wanted = { "1":15,"2":14,"3":13,"s":12,"4":11,"5":10,"6":9,"p":8,"7":7,"8":6,"9":5,"e":4,"*":3,"0":2,"#":1 }
    got = {}
    for key in wanted:
        m = Run(work,Cartridge(KEYS.format(4)),"-press","10:" + key)[0]
        got[key] = (m[0x301] >> 1) & 31 & 15
        if key == "5": five = m
    Check("Each key's code",got == wanted,str(got))
    lines = 262 * 20                                                                        # From frame 10 to 30
    Check("It is an interrupt, and again every 32 lines",five[0x300] & 0x40 == 0 and abs(((lines // 32) & 255) - five[0x303]) <= 4,str(five[0x303]))
    second = Cartridge(KEYS.format(5))
    Check("The second controller's, if it is chosen",(Run(work,second,"-press","10:/7")[0][0x301] >> 1) & 15 == 7 and Run(work,second,"-press","10:7")[0][0x303] == 0)
    third = Cartridge(KEYS.format(6))
    Check("The third's, if the console has one",Run(work,third,"-press","10://7")[0][0x303] != 0 and Run(work,third,"-ports","2","-press","10://7")[0][0x303] == 0)
    m = Run(work,Cartridge(KEYS.format(4)),"-press","10:t")[0]
    Check("The top button is BREAK, once, and SHIFT",(m[0x300] & 0x80) == 0 and (m[0x302] & 8) == 0 and m[0x303] == 1,str(m[0x300:0x304].hex()))
    m = Run(work,Cartridge(KEYS.format(4)),"-press","10:t5")[0]
    Check("With a key, its code has SHIFT and CONTROL",m[0x301] & 0xC0 == 0xC0 and (m[0x301] >> 1) & 15 == 10)

STICKS = """
    lda #{0} : sta $c01f
    jsr frame : sta $e80b : jsr frame
    lda $e800 : sta $300 : lda $e801 : sta $301 : lda $e802 : sta $302 : lda $e803 : sta $303 : lda $e806 : sta $304
    lda $c010 : sta $305 : lda $c011 : sta $306 : lda $c013 : sta $307
"""
def Sticks(work):
    def Go(presses,*options,power = 4): return Run(work,Cartridge("ldx #40\nagain: jsr frame : dex : bne again\n" + STICKS.format(power)),"-press","2:" + presses,*options,frames = 50)[0][0x300:0x308]
    Is("Sticks in the middle, and no buttons",Go("-"),[ 114 ] * 5 + [ 1,1,1 ])
    Is("Up and left, and the second's down and right, with their buttons",Go("ulf/drf"),[ 6,6,222,222,114,0,0,1 ])
    Is("The fourth's",Go("///rf"),[ 114,114,114,114,222,1,1,0 ])
    Is("    which a console with two hasn't",Go("///rf","-ports","2"),[ 114,114,114,114,228,1,1,1 ])
    Is("With no power, they are all the way over",Go("ul",power = 0)[:5],[ 228 ] * 5)
    Is("    but a trak-ball is in the middle",Go("ul","-mouse","ball",power = 0)[:3],[ 114,114,228 ])
    m = Go("ul","-stays")
    Check("One that stays gets there slowly",m[0] == 6 and m[1] == 6)
    m = Run(work,Cartridge("ldx #20\nagain: jsr frame : dex : bne again\n" + STICKS.format(4)),"-stays","-press","2:r 7:-")[0]
    Check("    and is where it was left",114 < m[0x300] < 200,str(m[0x300]))

# *******************************************************************************************
#
#                                     Commands, and a picture
#
# *******************************************************************************************

class Link:
    def __init__(self):
        for i in range(50):
            try: self.socket = socket.create_connection(("localhost",PORT),timeout = 5);break
            except OSError: time.sleep(0.1)
        self.file = self.socket.makefile("rwb")
    def __call__(self,command):
        self.file.write(command.encode() + b"\n");self.file.flush()
        while True:
            line = self.file.readline().decode("utf-8","replace").strip()
            if line.startswith(("OK","ERR")): return line

def Commands(work):
    with open(os.path.join(work,"t.a52"),"wb") as f: f.write(Cartridge(LOOK + "\nlda #$44 : sta $c01a",10))
    p = subprocess.Popen([ PROGRAM,"-storage",work,"-headless","-start","/t.a52","-control",str(PORT) ],stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL)
    try:
        link = Link()
        Check("HELLO",link("HELLO").startswith("OK ATARI5200CONTROL"))
        time.sleep(0.3)
        name = "t.a52".encode().hex().upper()
        Check("CART",name in link("CART").upper(),link("CART"))
        Check("KIND",link("KIND").endswith("Bounty Bob, 40K") and link("KIND 5").startswith("ERR") and link("KIND 7").endswith("8K first") and link("KIND 0").endswith("40K"))
        link("STICK 0 10 E0");time.sleep(0.1)
        pots = bytes.fromhex(link("CHIPS")[3:].replace(" ",""))[16:18]
        Check("STICK, and CHIPS",pots in (bytes([ 0x10,0xE0 ]),bytes([ 228,228 ])) and link("STICK 0 FF 0").startswith("ERR"),pots.hex())
        Check("KEYPAD, PORTS, MOUSE",link("KEYPAD 0 5") == "OK" and link("KEYPAD 0") == "OK" and link("KEYPAD 0 x").startswith("ERR") and link("PORTS 2") == "OK 2" and
              link("PORTS 3").startswith("ERR") and link("MOUSEIS 2") == "OK 2" and link("MOUSE 5 FFFB 1") == "OK")
        Check("PEEK",bytes.fromhex(link("PEEK 300 8").split()[-1])[4:] == bytes([ 8,9,8,9 ]))
        #
        #      A gamepad : four axes, a hat, and 12 buttons. It is a DualShock's number, so 1-4 are left, bottom, right, top.
        #
        pad = bytes.fromhex("05010905A10109300931093209351500 26FF0075089504 8102 0939 1500 2507 7504 9501 8142 0509 1901 290C 1500 2501 7501 950C 8102 C0".replace(" ",""))
        link("STICK 0");link("PORTS 4");link("MOUSEIS 0");link("RESET")
        link("REPORT D 54C09CC " + pad.hex())
        def Pad(x = 128,y = 128,x2 = 128,y2 = 128,hat = 8,buttons = 0):
            link("REPORT G 54C09CC " + (bytes([ x,y,x2,y2 ]) + struct.pack("<H",hat | buttons << 4)).hex());time.sleep(0.1)
            chips = bytes.fromhex(link("CHIPS")[3:].replace(" ",""))
            return list(chips[16:20])
        with open(os.path.join(work,"p.a52"),"wb") as f: f.write(Cartridge("lda #4 : sta $c01f : lda #2 : sta $e80f\nloop: lda $c010 : sta $300 : lda $e80f : sta $301 : lda $e809 : sta $302 : jmp loop"))
        link("CART " + b"/p.a52".hex());time.sleep(0.2)
        Check("A gamepad's stick is as far as it is pushed",Pad() == [ 114 ] * 4 and Pad(255,0) == [ 222,6,114,114 ] and 120 < Pad(160)[0] < 160,str(Pad(160)))
        Check("Its cross, and the right stick as the second's",Pad(hat = 6) == [ 6,114,114,114 ] and Pad(x2 = 255,y2 = 0) == [ 114,114,222,6 ],str(Pad(x2 = 255,y2 = 0)))
        def Seen(buttons):
            Pad(buttons = buttons);m = bytes.fromhex(link("PEEK 300 3").split()[-1]);Pad();return m[0],m[1] >> 3 & 1,(m[2] >> 1) & 15
        got = Seen(2),Seen(4)[1],Seen(0x200)[2],Seen(0x100)[2],Seen(1)[2],Seen(8)[2]
        Check("Its buttons : both kinds, START, PAUSE, * and #",got[0][:2] == (0,1) and got[1:] == (0,12,8,3,1),str(got))
    finally:
        p.terminate();p.wait()

def Picture(work):
    shot = os.path.join(work,"shot")
    Run(work,Cartridge("lda #$44 : sta $c01a"),"-screenshot",shot)
    data = open(shot,"rb").read();pixel = data[data.index(b"255\n") + 4:][(480 * 1280 + 640) * 3:][:3]
    Check("COLBK $44 is red",pixel[0] > 100 and pixel[0] > pixel[1] * 2 and pixel[0] > pixel[2] * 1.5,pixel.hex())

def Games(work,directory):
    files = sorted(f for f in glob.glob(os.path.join(directory,"**","*"),recursive = True) if f.lower().endswith((".a52",".bin",".rom",".car",".zip")))
    for path in files:
        shot = os.path.join(work,"shot")
        p = subprocess.run([ PROGRAM,"-storage",work,"-headless","-speed","0","-frames","1500","-load",path,"-screenshot",shot,
                             "-press","600:s 630:- 700:f 730:- 800:s 830:- 1000:f 1030:- 1100:rf" ],stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL)
        data = open(shot,"rb").read() if p.returncode == 0 else b""
        colours = { data[i:i + 3] for i in range(15,len(data) - 3,3 * 97) }
        Check(os.path.basename(path)[:70],p.returncode == 0 and len(colours) > 1)

with tempfile.TemporaryDirectory() as work:
    for test in (Kinds,Map,Keypad,Sticks,Picture,Commands): test(work)
    if len(sys.argv) > 1: Games(work,sys.argv[1])
print("The 5200 " + ("FAILED {0}".format(wrong) if wrong else "passed"))
sys.exit(wrong != 0)
