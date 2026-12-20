# PETSCII-style character screen. One ink per tile on black.
import struct,zlib
tiles={' ': [0]*8,'#':[255]*8,'/': [255>>(7-i) for i in range(8)],'\\':[255^((1<<(7-i))-1) for i in range(8)],'=':[170,85]*4,'-':[0]*4+[255]*4,'_':[255]*4+[0]*4,'o':[60,102,195,195,195,195,102,60],'O':[60,126,255,255,255,255,126,60],'.':[0,0,24,60,60,24,0,0],'+':[0,24,24,126,126,24,24,0],'(':[15,63,127,127,255,255,255,255],')':[240,252,254,254,255,255,255,255],':':[240,240,240,240,15,15,15,15]}
tiles['v']=[255^a for a in tiles['/']]
tiles['u']=[255^a for a in tiles['\\']]
tiles['[']=tiles['('][::-1]
tiles[']']=tiles[')'][::-1]
c={'g':'67ed57','d':'209d39','w':'fcffed','y':'ffb632','l':'caff87','b':'000000'}
screen=[[(' ','b')]*36 for i in range(24)]
def put(x,y,s,ink='g'):
 for i,ch in enumerate(s):screen[y][x+i]=(ch,ink)
put(14,2,'o','y');put(18,1,'.','y')
put(16,4,'(#)','y');put(16,5,'[##','y');put(19,5,'\\','y')
put(15,6,'.','y');put(18,6,'[]','y')
put(13,7,'.','y');put(17,8,'O','y');put(19,8,'.','y')
put(14,9,'--(##)--')
put(12,10,'/#########\\')
put(11,11,'/###########\\')
put(10,12,'/#############\\')
put(9,13,'/################\\')
put(8,14,'/###u=##############\\')
put(6,15,'-(######################)')
put(6,16,'v#######################]')
put(7,17,'v###################u')
put(7,18,'/################u')
put(5,19,'/(#################')
put(4,20,'/##___u  v_u  v##u /\\')
put(19,21,'v#####]')
put(20,22,'v___u')
put(14,10,'/--','l');put(13,11,'/','l')
put(12,12,'O','w');put(15,11,'.','w')
put(23,14,'(#)','w');put(24,15,'_]','w');put(26,15,'.','w')
put(18,15,'--','w');put(18,16,'v_','w')
put(10,14,'#u');put(12,14,' ','g')
put(7,16,'=','d');put(8,17,'==','d')
put(9,18,'===','d');put(12,18,'==','d')
put(8,19,'#######==','d');put(16,19,'==','d')
put(20,18,'===','d');put(23,17,'===','d');put(26,16,'===','d')
put(19,21,'v#=','d');put(20,22,'v___u','d')
put(5,20,'#___u','d');put(13,20,'v_u','d')
put(4,21,'.');put(29,19,'o');put(31,18,'.')
put(8,12,'.');put(24,10,'+','l')
put(16,4,"(#)","y");put(16,5,"# # ","y");put(16,6,"[#] ","y");put(17,5,".","y");put(20,6,"o","y")
put(11,14,"u ");put(13,14,"/");put(18,15,"--","w");put(18,16,"__","w");put(24,15,"__","w")
scale=3
def chunk(t,d):return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
s=bytearray()
for line in screen:
 for j in range(8):
  s.extend((b'\0'+b''.join(bytes.fromhex(c[ink if tiles[ch][j]&(128>>i) else 'b'])*scale for ch,ink in line for i in range(8)))*scale)
open('Bubbly-Slime-PETSCII.png','wb').write(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',36*8*scale,24*8*scale,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(s))+chunk(b'IEND',b''))
