"""Import the game's two HUD-free level renders into the cooked art folder."""
import os
from pathlib import Path

import unreal


def import_landscapes():
    source = Path(os.environ["SONGFENG_LANDSCAPES"])
    tasks = []
    for name in ("T_PinePass", "T_Frostford"):
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source / (name + ".png")))
        task.set_editor_property("destination_path", "/Game/Art")
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for task in tasks:
        imported = task.get_editor_property("imported_object_paths")
        if len(imported) != 1:
            raise ValueError(f"Import failed for {task.get_editor_property('filename')}")
        texture = unreal.load_asset(imported[0])
        if not isinstance(texture, unreal.Texture2D):
            raise ValueError(imported[0])
        texture.set_editor_property("never_stream", True)
        texture.set_editor_property("compression_no_alpha", True)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
        texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SHARPEN2)
        texture.set_editor_property("srgb", True)
        if not unreal.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False):
            raise RuntimeError(f"Cannot save {texture.get_name()}")
        unreal.log(f"CHAPTER_ART imported {texture.get_name()}")


import_landscapes()
