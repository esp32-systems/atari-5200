#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Atari 5200 in control.py.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

from control import *

NAME = "the 5200"
GREETING = "ATARI5200CONTROL"
ROMS = "atari-5200"
HAS = "try turbo sound network profile load joy mouse"
REGISTERS = [ "A","X","Y","S","P","PC" ]
FLAGS = ("P","NV-BDIZC")
JOYSTICK = { "up":1,"down":2,"left":4,"right":8,"fire":16,"top":32 }
PLAYERS = { "1":"0","2":"1","3":"2","4":"3" }
START_DIRECTORY = "/software/atari-5200"
KINDS = [ "auto","4k","8k","one","two","32k","bounty","bounty2","super" ]
MICE = [ "none","stick","ball" ]
KEYPAD = { "start":"s","pause":"p","reset":"r" }

def OneOf(link,command,names,words):
    if words and words[0].lower() not in names: raise ControlError("it is one of " + " ".join(names))
    return link.Command(command,*[ str(names.index(w.lower())) for w in words ])

@Command("cart [name | -]","what cartridge is in, or change it","media",(0,1))
def Cart(link,storage,words,args):
    kind,banks,name = (link.Command("CART",*[ Given(w) for w in words ],timeout = 60) + "  ").split(" ")[:3]
    ShowIn("cartridge",Text(name) + ", " + KINDS[int(kind,16)] + ", banks " + " ".join(banks) if name else "")

@Command("start <file>","put in a cartridge that is on the storage, and start it","media",(1,1))
def Start(link,storage,words,args):
    link.Command("CART",Name(words[0]),timeout = 60)

@Command("kind [auto | 4k | 8k | one | two | 32k | bounty | bounty2 | super]","show or set the cartridge's kind (one, two : 16K in that many chips). Then reset","media",(0,1))
def CartridgeKind(link,storage,words,args):
    print(OneOf(link,"KIND",KINDS,words).split(" ",1)[1])

@Command("reset","turn it off and on")
def Reset(link,storage,words,args):
    link.Command("RESET")

@Command("ports [4 | 2]","show or set how many controllers the console has. Then reset",words = (0,1))
def Ports(link,storage,words,args):
    print(int(link.Command("PORTS",*words),16),"controllers")

@Command("mouseis [none | stick | ball]","show or set what the mouse is","input",(0,1))
def MouseIs(link,storage,words,args):
    print(MICE[int(OneOf(link,"MOUSEIS",MICE,words),16)])

@Command("keypad <key> [controller]","press 0-9 * # start pause or reset, on controller 1 to 4","input",(1,2))
def Keypad(link,storage,words,args):
    key = KEYPAD.get(words[0].lower(),words[0])
    player = PLAYERS.get(words[1] if len(words) > 1 else "1")
    if len(key) != 1 or player is None: raise ControlError("usage : keypad <key> [controller]")
    link.Command("KEYPAD",player,key)
    time.sleep(0.15)
    link.Command("KEYPAD",player)

@Command("stick <across> <down> [controller]","hold a stick there (0-228, 114 is the middle), or \"stick free\"","input",(1,3))
def Stick(link,storage,words,args):
    if words[0] == "free":
        for n in range(4): link.Command("STICK",str(n))
        return
    player = PLAYERS.get(words[2] if len(words) > 2 else "1")
    if len(words) < 2 or player is None: raise ControlError("usage : stick <across> <down> [controller]")
    link.Command("STICK",player,*[ "{0:X}".format(int(w)) for w in words[:2] ])

@Command("chips","POKEY's registers and pots, and ANTIC's","memory")
def Chips(link,storage,words,args):
    data = bytes.fromhex(link.Command("CHIPS"))
    print("POKEY    ",data[:16].hex(" "))
    print("Pots     "," ".join(str(n) for n in data[16:24]))
    names = [ "DMACTL","CHACTL","list","list+1","PMBASE","CHBASE","NMIEN","NMIST" ]
    print("ANTIC    "," ".join("{0} {1:02x}".format(n,v) for n,v in zip(names,data[24:])))

@Command("regs [reg=value ...]","show the registers, or change them (A X Y S P PC)","memory",(0,MANY))
def Registers(link,storage,words,args):
    SetRegisters(link,words)
    ShowRegisters(link,link.Command("REGS").split())
