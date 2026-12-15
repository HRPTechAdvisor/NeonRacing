import {readFile,writeFile,rm,readdir} from 'node:fs/promises';
import sharp from 'sharp';
const dir='public/branding/';
const svg=await readFile(dir+'neonracing-mark.svg');
for(const name of await readdir(dir)){if(name.startsWith('librecorsa-')&&name.endsWith('.svg')) await writeFile(dir+name,svg);}
await rm(dir+'legacy',{recursive:true,force:true});
const sizes={'icon-192.png':192,'icon-512.png':512,'icon-maskable-192.png':192,'icon-maskable-512.png':512,'icon-monochrome-512.png':512,'apple-touch-icon.png':180,'favicon-16.png':16,'favicon-32.png':32};
for(const [name,size] of Object.entries(sizes)){let image=sharp(svg).resize(size,size);if(name.includes('maskable')||name.includes('apple')){const inner=Math.round(size*.7);const buf=await sharp(svg).resize(inner,inner).png().toBuffer();image=sharp({create:{width:size,height:size,channels:4,background:'#090b12'}}).composite([{input:buf,gravity:'centre'}]);}if(name.includes('monochrome'))image=image.grayscale();await image.png().toFile(dir+name);}
const png=await sharp(svg).resize(48,48).png().toBuffer();const header=Buffer.alloc(22);header.writeUInt16LE(1,2);header.writeUInt16LE(1,4);header[6]=48;header[7]=48;header.writeUInt16LE(1,10);header.writeUInt16LE(32,12);header.writeUInt32LE(png.length,14);header.writeUInt32LE(22,18);await writeFile('public/favicon.ico',Buffer.concat([header,png]));
