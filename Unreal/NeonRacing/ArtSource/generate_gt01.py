import bpy, math, os
from mathutils import Vector
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
def mat(name,color,metal=0,rough=.4):
 m=bpy.data.materials.new(name); m.diffuse_color=(*color,1); m.use_nodes=True
 p=m.node_tree.nodes.get('Principled BSDF'); p.inputs['Base Color'].default_value=(*color,1); p.inputs['Metallic'].default_value=metal; p.inputs['Roughness'].default_value=rough
 return m
paint=mat('Titanium Violet',(.12,.025,.28),.75,.23); glass=mat('Obsidian Glass',(.012,.025,.045),.65,.12); rubber=mat('Tire Rubber',(.012,.014,.016),0,.8); alloy=mat('Machined Alloy',(.36,.42,.48),.85,.2); carbon=mat('Carbon Composite',(.025,.03,.04),.2,.45); light=mat('Ice Blue',(.1,.7,1),.2,.18); red=mat('Rear Signal',(.9,.025,.06),.2,.2)
def finish(o,name,m,bevel=0):
 o.name=name; o.data.materials.append(m)
 if bevel:
  b=o.modifiers.new('Machined edges','BEVEL'); b.width=bevel; b.segments=3
  o.modifiers.new('Weighted normals','WEIGHTED_NORMAL')
 return o
def box(name,loc,dim,m,bevel=.035):
 bpy.ops.mesh.primitive_cube_add(size=1,location=loc); o=bpy.context.object; o.dimensions=dim; bpy.ops.object.transform_apply(location=False,rotation=False,scale=True); return finish(o,name,m,bevel)
def loft(name,sections,m):
 # x, half-width, bottom, top, upper shoulder width fraction
 verts=[]
 for x,w,b,t,k in sections:
  verts.extend([(x,-w,b),(x,w,b),(x,w,b+(t-b)*.48),(x,w*k,t),(x,-w*k,t),(x,-w,b+(t-b)*.48)])
 faces=[tuple(reversed(range(6)))]
 for i in range(len(sections)-1):
  for j in range(6): faces.append((i*6+j,i*6+(j+1)%6,(i+1)*6+(j+1)%6,(i+1)*6+j))
 faces.append(tuple(range((len(sections)-1)*6,len(sections)*6)))
 mesh=bpy.data.meshes.new(name); mesh.from_pydata(verts,[],faces); mesh.update(); o=bpy.data.objects.new(name,mesh); bpy.context.collection.objects.link(o); return finish(o,name,m,.065)
loft('Sculpted GT shell',[(-2.25,.72,.32,.64,.75),(-1.85,.96,.27,.86,.82),(-1.15,1.01,.25,.91,.85),(-.35,.94,.25,.82,.89),(.65,.94,.24,.75,.85),(1.45,1.01,.25,.72,.83),(2.1,.83,.28,.51,.72),(2.28,.68,.32,.43,.78)],paint)
loft('Panoramic canopy',[(-1.35,.67,.79,.86,.9),(-.85,.72,.79,1.22,.74),(-.3,.73,.78,1.37,.74),(.22,.68,.75,1.30,.72),(.92,.57,.73,.79,.8)],glass)
box('Front splitter',(2.04,0,.23),(.48,1.78,.11),carbon)
box('Rear diffuser',(-2.0,0,.24),(.48,1.8,.16),carbon)
for side in (-1,1):
 box('Side skirt',(0,side*.94,.24),(2.7,.16,.16),carbon)
 box('Headlight',(2.12,side*.57,.48),(.19,.45,.085),light)
 box('Taillight',(-2.16,side*.58,.59),(.13,.53,.09),red)
 box('Wing support',(-1.82,side*.55,.88),(.16,.09,.45),carbon)
 for x in (-1.38,1.35):
  bpy.ops.mesh.primitive_torus_add(major_segments=64,minor_segments=16,location=(x,side*.94,.39),rotation=(math.pi/2,0,0),major_radius=.30,minor_radius=.09); finish(bpy.context.object,'Performance tire',rubber)
  bpy.ops.mesh.primitive_cylinder_add(vertices=64,radius=.28,depth=.17,location=(x,side*.99,.39),rotation=(math.pi/2,0,0)); finish(bpy.context.object,'Forged rim',alloy,.015)
  bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=.19,depth=.18,location=(x,side*1.01,.39),rotation=(math.pi/2,0,0)); finish(bpy.context.object,'Brake disc',carbon)
  for n in range(5):
   a=n*2*math.pi/5; o=box('Rim spoke',(x+.115*math.cos(a),side*1.115,.39+.115*math.sin(a)),(.24,.035,.044),alloy,.008); o.rotation_euler.y=-a
box('Aero wing',(-1.88,0,1.12),(.43,1.85,.11),carbon)
for o in list(bpy.context.scene.objects):
 if o.type=='MESH':
  bpy.context.view_layer.objects.active=o; o.select_set(True)
  for mod in list(o.modifiers):
   try: bpy.ops.object.modifier_apply(modifier=mod.name)
   except RuntimeError: pass
  o.select_set(False)
bpy.ops.object.select_all(action='SELECT')
out=os.environ['NR_ASSET_OUT']; os.makedirs(out,exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out,'NR_GT01.blend'))
bpy.ops.export_scene.fbx(filepath=os.path.join(out,'NR_GT01.fbx'),use_selection=True,apply_unit_scale=True,axis_forward='-Y',axis_up='Z')
print('NR_GT01 original vehicle exported')
