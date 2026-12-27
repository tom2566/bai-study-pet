import subprocess,pathlib,sys
from PIL import Image,ImageDraw,ImageFont
P=pathlib.Path('/tmp/bai-fullbody/greet386/frames');dest='/tmp/Bai-fullbody-greet-technical.mp4';W,H=640,480;bg=(32,40,55,255);font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',14)
pr=subprocess.Popen(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-r','24','-s',f'{W}x{H}','-i','-','-c:v','libx264','-crf','16','-pix_fmt','yuv420p','-movflags','faststart',dest],stdin=subprocess.PIPE)
for i in range(288):
 frame=Image.open(P/f'{i:04d}.png').convert('RGBA');im=Image.new('RGBA',(W,H),bg);im.alpha_composite(frame,((W-386)//2,(H-386)//2));d=ImageDraw.Draw(im);d.text((16,13),'Independent full-body rig / technical experiment',font=font,fill=(230,234,245));d.text((16,451),'386 px · actual real-time parameters · face under revision',font=font,fill=(183,196,215));pr.stdin.write(im.convert('RGB').tobytes())
pr.stdin.close();assert pr.wait()==0
