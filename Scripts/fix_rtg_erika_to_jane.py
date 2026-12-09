"""
Fixes RTG_Erika_to_Jane in Unreal Engine 5.8:
1. Auto-aligns Jane's Target Retarget Pose (Default) to match Erika's T-pose
   (arms horizontal, forearms/hands aligned, legs straight) and snaps to ground.
2. Configures FK Chains (LeftArm, RightArm, LeftClavicle, RightClavicle,
   LeftLeg, RightLeg, Spine, Head) to RotationMode=Interpolated, TranslationMode=None.
3. Cleans up Op Stack: disables Run IK Rig & Root Motion; enables Pelvis Motion
   (ScaleHorizontal=0.0, ScaleVertical=1.0) and FK Chains.
4. Saves RTG_Erika_to_Jane and batch-exports /Game/Erika locomotion animations
   onto Jane_UE_IK_Skeleton.

Run in Unreal Editor:
  Tools -> Execute Python Script... -> select this file
  (Make sure the "Python Editor Script Plugin" is enabled in Edit -> Plugins.)
"""

import unreal

# ---------------------------------------------------------------------------
# Configuration
# ---------------------------------------------------------------------------
RETARGETER_PATH = "/Game/Character/RTG_Erika_to_Jane"
SOURCE_MESH_PATH = "/Game/Erika_Archer"
TARGET_MESH_PATH = "/Game/Character/Jane_UE_IK"
SOURCE_ANIMS_FOLDER = "/Game/Erika"
OUTPUT_ANIMS_FOLDER = "/Game/Character/Animations"
OUTPUT_PREFIX = "Jane_"
OUTPUT_SUFFIX = ""

FK_TARGET_CHAINS = {
    "leftarm",
    "rightarm",
    "leftclavicle",
    "rightclavicle",
    "leftleg",
    "rightleg",
    "spine",
    "head",
}


def log(msg: str) -> None:
    unreal.log(f"[FixRTG] {msg}")


def log_warn(msg: str) -> None:
    unreal.log_warning(f"[FixRTG] {msg}")


def main() -> None:
    retargeter = unreal.load_asset(RETARGETER_PATH)
    if not retargeter:
        raise RuntimeError(f"Could not load IK Retargeter: {RETARGETER_PATH}")

    source_mesh = unreal.load_asset(SOURCE_MESH_PATH)
    target_mesh = unreal.load_asset(TARGET_MESH_PATH)
    if not source_mesh or not target_mesh:
        raise RuntimeError(
            f"Could not load meshes: source={SOURCE_MESH_PATH}, target={TARGET_MESH_PATH}"
        )

    controller = unreal.IKRetargeterController.get_controller(retargeter)
    if not controller:
        raise RuntimeError("Failed to get IKRetargeterController.")

    # Ensure preview meshes are assigned
    if not controller.get_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE):
        controller.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, source_mesh)
    if not controller.get_preview_mesh(unreal.RetargetSourceOrTarget.TARGET):
        controller.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, target_mesh)

    # -----------------------------------------------------------------------
    # 1. Fix Target Retarget Pose (A-pose -> T-pose matching Erika)
    # -----------------------------------------------------------------------
    target_pose_name = controller.get_current_retarget_pose_name(
        unreal.RetargetSourceOrTarget.TARGET
    )
    log(f"Target retarget pose: {target_pose_name}")

    # Reset target pose first so we don't accumulate stale offsets
    controller.reset_retarget_pose(
        target_pose_name, [], unreal.RetargetSourceOrTarget.TARGET
    )

    # Auto-align all mapped chains on Target (Jane) to match Source (Erika's T-pose)
    # Uses world-space chain directions so bone local axis conventions are respected.
    controller.auto_align_all_bones(
        unreal.RetargetSourceOrTarget.TARGET,
        unreal.RetargetAutoAlignMethod.CHAIN_TO_CHAIN,
    )

    # Snap Jane's feet back to ground height
    controller.snap_bone_to_ground(
        unreal.Name("None"), unreal.RetargetSourceOrTarget.TARGET
    )
    log("Auto-aligned Target retarget pose (ChainToChain) and snapped to ground.")

    # -----------------------------------------------------------------------
    # 2 & 3. Clean up Op Stack + Configure Pelvis Motion & FK Chains
    # -----------------------------------------------------------------------
    num_ops = controller.get_num_retarget_ops()
    log(f"Inspecting {num_ops} ops in Op Stack:")

    for idx in range(num_ops):
        op_name = str(controller.get_op_name(idx))
        op_name_lower = op_name.lower()
        op_ctrl = controller.get_op_controller(idx)
        ctrl_type = type(op_ctrl).__name__ if op_ctrl else "None"
        log(f"  [{idx}] '{op_name}' (controller={ctrl_type})")

        # Disable Run IK Rig (removes 'no IK goal assigned' warnings)
        if "run ik rig" in op_name_lower or "runikrig" in op_name_lower or "RunIKRig" in ctrl_type:
            controller.set_retarget_op_enabled(idx, False)
            log(f"      -> Disabled '{op_name}'")
            continue

        # Disable Root Motion
        if "root motion" in op_name_lower or "rootmotion" in op_name_lower or "RootMotion" in ctrl_type:
            controller.set_retarget_op_enabled(idx, False)
            log(f"      -> Disabled '{op_name}'")
            continue

        # Enable & configure Pelvis Motion
        if isinstance(op_ctrl, unreal.IKRetargetPelvisMotionController):
            controller.set_retarget_op_enabled(idx, True)
            settings = op_ctrl.get_settings()
            settings.scale_horizontal = 0.0
            settings.scale_vertical = 1.0
            op_ctrl.set_settings(settings)
            log(
                f"      -> Enabled '{op_name}' (ScaleHorizontal=0.0, ScaleVertical=1.0)"
            )
            continue

        # Enable & configure FK Chains
        if isinstance(op_ctrl, unreal.IKRetargetFKChainsController):
            controller.set_retarget_op_enabled(idx, True)
            settings = op_ctrl.get_settings()
            updated_chains = []
            all_chain_names = []
            for chain in settings.chains_to_retarget:
                cname = str(chain.target_chain_name)
                all_chain_names.append(cname)
                if cname.lower() in FK_TARGET_CHAINS:
                    chain.enable_fk = True
                    chain.rotation_mode = unreal.FKChainRotationMode.INTERPOLATED
                    chain.translation_mode = unreal.FKChainTranslationMode.NONE
                    updated_chains.append(cname)
            op_ctrl.set_settings(settings)
            log(f"      -> Enabled '{op_name}'. Available chains: {all_chain_names}")
            log(
                f"      -> Set RotationMode=Interpolated, TranslationMode=None on: {updated_chains}"
            )
            continue

    # -----------------------------------------------------------------------
    # 4. Save RTG_Erika_to_Jane & Batch Re-export Locomotion Animations
    # -----------------------------------------------------------------------
    saved = unreal.EditorAssetLibrary.save_loaded_asset(retargeter)
    log(f"Saved {RETARGETER_PATH}: {saved}")

    # Collect all AnimSequence assets under /Game/Erika
    asset_registry = unreal.AssetRegistryHelpers.get_asset_registry()
    all_assets = asset_registry.get_assets_by_path(
        SOURCE_ANIMS_FOLDER, recursive=True
    )
    anim_assets = [
        a for a in all_assets if a.asset_class_path.asset_name == "AnimSequence"
    ]

    if not anim_assets:
        log_warn(f"No AnimSequence assets found under {SOURCE_ANIMS_FOLDER}.")
        return

    log(
        f"Batch retargeting {len(anim_assets)} animations from {SOURCE_ANIMS_FOLDER} "
        f"-> {OUTPUT_ANIMS_FOLDER}:"
    )
    for a in anim_assets:
        log(f"  - {a.asset_name}")

    inputs = unreal.IKRetargetBatchOperationInputs()
    inputs.assets_to_retarget = anim_assets
    inputs.source_mesh = source_mesh
    inputs.target_mesh = target_mesh
    inputs.ik_retarget_asset = retargeter
    inputs.target_path = OUTPUT_ANIMS_FOLDER
    inputs.prefix = OUTPUT_PREFIX
    inputs.suffix = OUTPUT_SUFFIX
    inputs.use_source_path = False
    inputs.include_referenced_assets = False
    inputs.overwrite_existing_files = True
    inputs.retain_additive_flags = True

    exported = unreal.IKRetargetBatchOperation.run_batch_retarget(inputs)
    log(f"Batch retarget complete! Exported {len(exported)} animation assets:")
    for asset_data in exported:
        obj = asset_data.get_asset()
        if obj:
            unreal.EditorAssetLibrary.save_loaded_asset(obj)
        log(f"  - {asset_data.package_name}")

    log(
        "Done! Open RTG_Erika_to_Jane to visually verify palm/wrist roll and "
        "fine-tune Hand_L/R in the Target Retarget Pose if needed."
    )


if __name__ == "__main__":
    main()
