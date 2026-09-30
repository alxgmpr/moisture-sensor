"""Project use of KiCad Library Tools' example footprint construction API.
Vishay 84286 rev 1.8, p10: side-view 0.7 x 1.4 pads, 1.27 pitch.
Local -Y is the optical viewing direction; PCB top corresponds to up in use.
"""
from KicadModTree import Footprint,FootprintType,Property,Pad,Rectangle,Line,Model,KicadFileHandler
from pathlib import Path
n='Vishay_VEML7700_TR_SideView'; f=Footprint(n,FootprintType.SMD)
f.setDescription('VEML7700-TR side view; Vishay 84286 rev1.8 p10; optical axis -Y, center 1.95mm above PCB')
f.setTags('VEML7700-TR side-view optical upward')
f.append(Property(name=Property.REFERENCE,text='REF**',at=[0,3.2],layer='F.SilkS'))
f.append(Property(name=Property.VALUE,text=n,at=[0,4.4],layer='F.Fab'))
f.append(Rectangle(start=[-3.4,-0.5],end=[3.4,1.85],layer='F.Fab',width=0.1))
f.append(Rectangle(start=[-3.7,-1.0],end=[3.7,2.15],layer='F.CrtYd',width=0.05))
for p,x in enumerate([-1.905,-.635,.635,1.905],1):
 f.append(Pad(number=p,type=Pad.TYPE_SMT,shape=Pad.SHAPE_RECT,at=[x,0],size=[.7,1.4],layers=Pad.LAYERS_SMT))
for a,b in [([-3.5,-.6],[-3.5,1.95]),([-3.5,1.95],[3.5,1.95]),([3.5,1.95],[3.5,-.6]),([-3.5,-.6],[-2.6,-.6])]:f.append(Line(start=a,end=b,layer='F.SilkS',width=.12))
f.append(Line(start=[0,-.9],end=[0,-1.8],layer='Dwgs.User',width=.15))
f.append(Model(filename='${KIPRJMOD}/lib/VEML7700-TR-envelope.step',at=[0,0,0],scale=[1,1,1],rotate=[0,0,0]))
KicadFileHandler(f).writeFile('lib/footprints.pretty/'+n+'.kicad_mod')
