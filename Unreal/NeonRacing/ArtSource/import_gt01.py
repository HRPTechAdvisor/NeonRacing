import unreal, os
root=unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
src=os.path.join(root,'ArtSource','NR_GT01.fbx')
task=unreal.AssetImportTask()
task.filename=src
task.destination_path='/Game/NeonRacing/Vehicles'
task.destination_name='NR_GT01'
task.automated=True
task.replace_existing=True
task.save=True
opts=unreal.FbxImportUI()
opts.import_mesh=True
opts.import_as_skeletal=False
opts.import_materials=True
opts.import_textures=False
opts.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
opts.automated_import_should_detect_type=False
opts.static_mesh_import_data.combine_meshes=True
opts.static_mesh_import_data.auto_generate_collision=False
task.options=opts
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
unreal.log('NR_IMPORT_PATHS '+str(task.imported_object_paths))
mesh=unreal.load_asset('/Game/NeonRacing/Vehicles/NR_GT01')
if not isinstance(mesh,unreal.StaticMesh): raise RuntimeError('Combined mesh not found')
unreal.log('NR_MESH_BOUNDS '+str(mesh.get_bounds()))
unreal.EditorAssetLibrary.save_directory('/Game/NeonRacing/Vehicles')