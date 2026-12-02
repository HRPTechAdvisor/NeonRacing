import unreal
E=unreal.MaterialEditingLibrary
A=unreal.AssetToolsHelpers.get_asset_tools()
D='/Game/NeonRacing/Materials'
def material(name,color,metal,rough,emissive=None):
 path=D+'/'+name
 m=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else A.create_asset(name,D,unreal.Material,unreal.MaterialFactoryNew())
 E.delete_all_material_expressions(m)
 def rgb(value,prop,y):
  n=E.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-450,y)
  n.set_editor_property('constant',unreal.LinearColor(*value,1))
  E.connect_material_property(n,'',prop)
 def scalar(value,prop,y):
  n=E.create_material_expression(m,unreal.MaterialExpressionConstant,-450,y)
  n.set_editor_property('r',value); E.connect_material_property(n,'',prop)
 rgb(color,unreal.MaterialProperty.MP_BASE_COLOR,-200)
 scalar(metal,unreal.MaterialProperty.MP_METALLIC,0)
 scalar(rough,unreal.MaterialProperty.MP_ROUGHNESS,180)
 if emissive: rgb(emissive,unreal.MaterialProperty.MP_EMISSIVE_COLOR,360)
 E.recompile_material(m); unreal.EditorAssetLibrary.save_loaded_asset(m)
 return m
road=material('M_Asphalt',(.028,.032,.038),.0,.46)
# procedural mineral grain via world-space noise
n=E.create_material_expression(road,unreal.MaterialExpressionNoise,-700,500)
n.set_editor_property('scale',.25)
E.connect_material_property(n,'',unreal.MaterialProperty.MP_ROUGHNESS)
E.recompile_material(road); unreal.EditorAssetLibrary.save_loaded_asset(road)
material('M_Concrete',(.16,.18,.21),0,.82)
material('M_Glass',(.022,.045,.075),.75,.16)
material('M_WhiteMark',(.72,.78,.82),0,.48)
material('M_NeonCyan',(.015,.22,.35),.1,.25,(.05,3,6))
material('M_NeonRose',(.3,.012,.08),.1,.25,(5,.05,1))
material('M_Metal',(.09,.11,.15),.75,.24)
mesh=unreal.load_asset('/Game/NeonRacing/Vehicles/NR_GT01')
spec={'Titanium_Violet':((.12,.025,.28),.78,.19,None),'Obsidian_Glass':((.012,.025,.045),.65,.12,None),'Tire_Rubber':((.012,.014,.016),0,.85,None),'Machined_Alloy':((.36,.42,.48),.85,.2,None),'Carbon_Composite':((.025,.03,.04),.2,.45,None),'Ice_Blue':((.1,.7,1),.2,.18,(.3,2,4)),'Rear_Signal':((.9,.025,.06),.2,.2,(4,.04,.1))}
for i,slot in enumerate(mesh.get_editor_property('static_materials')):
 key=str(slot.material_slot_name)
 if key not in spec and slot.material_interface: key=slot.material_interface.get_name()
 if key in spec: mesh.set_material(i,material('M_GT_'+key,*spec[key]))
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
unreal.log('NR_SURFACE_PASS_COMPLETE')
