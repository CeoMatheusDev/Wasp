# SPDX-FileCopyrightText: Copyright (c) 2022-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

#from pxr import Gf, UsdGeom, UsdPhysics, PhysxSchema
#import omni.physx
from omni.physxtests.utils.physicsBase import PhysicsKitStageAsyncTestCase
from omni.physxtests import utils
from pathlib import Path
import omni.usd
import carb.settings
import os
import tempfile
import unittest
from pxr import Usd, UsdGeom, UsdPhysics, Gf, Sdf, Tf, UsdUtils, PhysxSchema

from omni.physxpvd.scripts.extension import PhysxPvdExtension, get_physx_pvd_interface

from omni.physxpvd.scripts.omniusd_to_physxusd.omniusd_to_physxusd import ConvertOmniPvdToPhysXUSD

from omni.physx.scripts import physicsUtils, particleUtils, deformableUtils
from omni.physxfoundation import get_physx_foundation_interface
import time

def get_or_create_stage(path):
    try:
        stage = Usd.Stage.Open(path)
    except:
        stage = Usd.Stage.CreateNew(path)
    layer = stage.GetRootLayer();
    if layer != None:
        layer.Clear();
    return stage

def setup_env_2(stage, envID, envPos):
    for i in range(10):
        # Create a falling box
        boxPath = "/World/env_2_" + str(envID) + "/Box"
        box = physicsUtils.add_rigid_box(
            stage, 
            boxPath,
            size=Gf.Vec3d(1.0, 1.0, 1.0),
            density=1.0
        )
        # Position the box abwpe the ground
        box.GetAttribute("xformOp:translate").Set(Gf.Vec3d(envPos[0]+i*2.0, envPos[1] + i*2.0 + 4.0, envPos[2]))

def setup_env(stage, envID, envPos):
    for i in range(10):
        # Create a falling box
        boxPath = "/World/env_1_" + str(envID) + "/Box"
        box = physicsUtils.add_rigid_box(
            stage, 
            boxPath,
            size=Gf.Vec3d(1.0, 1.0, 1.0),
            density=1.0
        )
        # Position the box abwpe the ground
        box.GetAttribute("xformOp:translate").Set(Gf.Vec3d(envPos[0]+i*2.0, envPos[1] + i*2.0 + 4.0, envPos[2]))


def create_rope_articulation(stage,
                            envID,
                            initPos,
                            scale = 0.42,
                            nbBoxes = 15
):
    radius = 1.0 * scale
    halfHeight = 1.0 * scale
    
    pos = Gf.Vec3f(0.0, 0.0, 0.0)

    articulationPath = "/World/env_1_" + str(envID) + "/articulation"
    UsdGeom.Xform.Define(stage, articulationPath)
    UsdPhysics.ArticulationRootAPI.Apply(stage.GetPrimAtPath(articulationPath))

    parentName = articulationPath

    # Create rope
    for i in range(nbBoxes):
        # link
        linkName = articulationPath + "/articulationLink" + str(i)

        if i != 0:
            aticulatedJointName = articulationPath + "/articulatedRevoluteJoint" + str(i)

            component = UsdPhysics.RevoluteJoint.Define(stage, aticulatedJointName)
            val0 = [Sdf.Path(parentName)]
            val1 = [Sdf.Path(linkName)]

            if parentName != "":
                component.CreateBody0Rel().SetTargets(val0)
            component.CreateLocalPos0Attr().Set(Gf.Vec3f(radius + halfHeight, 0.0, 0.0))
            component.CreateLocalRot0Attr().Set(Gf.Quatf(1.0))

            component.CreateBody1Rel().SetTargets(val1)
            component.CreateLocalPos1Attr().Set(Gf.Vec3f(-(radius + halfHeight), 0.0, 0.0))
            component.CreateLocalRot1Attr().Set(Gf.Quatf(1.0))

            component.CreateAxisAttr("Z")
            component.CreateLowerLimitAttr(float(-180 / 32.0))
            component.CreateUpperLimitAttr(float(180 / 32.0))
        else:
            aticulatedJointName = articulationPath + "/rootJoint"
            component = UsdPhysics.FixedJoint.Define(stage, aticulatedJointName)

            val1 = [Sdf.Path(linkName)]
            component.CreateLocalPos0Attr().Set(initPos)
            component.CreateLocalRot0Attr().Set(Gf.Quatf(1.0))

            component.CreateBody1Rel().SetTargets(val1)
            component.CreateLocalPos1Attr().Set(Gf.Vec3f(0.0, 0.0, 0.0))
            component.CreateLocalRot1Attr().Set(Gf.Quatf(1.0))
            
        capsuleGeom = UsdGeom.Capsule.Define(stage, linkName)
        capsulePrim = stage.GetPrimAtPath(linkName)
        capsuleGeom.CreateHeightAttr(halfHeight)
        capsuleGeom.CreateRadiusAttr(radius)
        capsuleGeom.CreateAxisAttr("X")
        capsuleGeom.AddTranslateOp().Set(initPos + pos)
        capsuleGeom.AddOrientOp().Set(Gf.Quatf(1.0))
        capsuleGeom.AddScaleOp().Set(Gf.Vec3f(1.0, 1.0, 1.0))
        #capsuleGeom.CreateDisplayColorAttr().Set([demo.get_primary_color()])

        UsdPhysics.CollisionAPI.Apply(capsulePrim)
        UsdPhysics.RigidBodyAPI.Apply(capsulePrim)            
        UsdPhysics.MassAPI.Apply(capsulePrim).CreateMassAttr().Set(1.0)  # Add mass of 1.0 to each link

        parentName = linkName
        pos[0] += (radius + halfHeight) * 2.0

class OmniPVDBaseTests(PhysicsKitStageAsyncTestCase):
    async def test_wpd_to_usd(self):
        filePath2 = str(Path(__file__).parent.parent.parent.parent.parent.joinpath("data/various.wpd"))
        upAxis = 1
        usdaType = 1

        # Just test the reading by passing an empty string for the output path
        self.assertTrue(get_physx_pvd_interface().wpd_to_usd(filePath2, "", upAxis, usdaType))
            
    async def test_messages(self):

        physxPvdInterface = get_physx_pvd_interface()

        messages = physxPvdInterface.get_messages()
        self.assertTrue(len(messages)==0, f"WPD messages not empty")

        ########################################################################
        # messages.wpd was created from the PhysX SDK unit test: OmniPvdPhysXTests.testRecordMessage
        # while also at the very top of the file: physics\physx\test\unittests\OmniPvd\src\OmniPvdPhysXTests.cpp
        # in the function: virtual void TearDown()
        # the if statement is set to true with the intended output WPD file
        # if (true)
		# {
		#    char binaryDumpFileName[] = "d:/wpd_dumps/messages.wpd";
        #
        # Execute the unit test like : --gtest_filter=*OmniPvdPhysXTests.testRecordMessage* for the SDKUnitTests project
        # to output the desired messages.wpd file for this OmniPhysics test
        ########################################################################

        filePathWPD = str(Path(__file__).parent.parent.parent.parent.parent.joinpath("data/messages.wpd"))
        upAxis = 1
        usdaType = 1
        # Load the WPD
        self.assertTrue(physxPvdInterface.wpd_to_usd(filePathWPD, "", upAxis, usdaType))
        messages = physxPvdInterface.get_messages()
        self.assertTrue(len(messages)>0, f"No WPD messages found")

        # Test the other path for messages to be filled
        physxPvdInterface.load_wpd(filePathWPD)
        messages = physxPvdInterface.get_messages()
        self.assertTrue(len(messages)>0, f"No WPD messages found")

    async def test_wpd_wper_with_layer_creation_propagates_writer_failure(self):
        wpd_path = str(Path(__file__).parent.parent.parent.parent.parent.joinpath("data/messages.wpd"))
        omni_data_path = carb.tokens.get_tokens_interface().resolve("${omni_data}")

        with tempfile.TemporaryDirectory(prefix="omnipvd_writer_failure_", dir=omni_data_path) as temp_dir:
            temp_path = Path(temp_dir)

            prototype_path = temp_path / "prototype.usda"
            prototype_stage = Usd.Stage.CreateNew(prototype_path.as_posix())
            prototype = UsdGeom.Xform.Define(prototype_stage, "/Prototype")
            prototype_stage.SetDefaultPrim(prototype.GetPrim())
            box = UsdGeom.Cube.Define(prototype_stage, "/Prototype/Box")
            UsdPhysics.RigidBodyAPI.Apply(box.GetPrim())
            prototype_stage.GetRootLayer().Save()
            prototype_stage = None

            input_path = temp_path / "input.usda"
            input_stage = Usd.Stage.CreateNew(input_path.as_posix())
            UsdGeom.Xform.Define(input_stage, "/World")
            instance = UsdGeom.Xform.Define(input_stage, "/World/Instance").GetPrim()
            instance.GetReferences().AddReference(prototype_path.as_posix())
            instance.SetInstanceable(True)
            input_stage.GetRootLayer().Save()

            self.assertTrue(input_stage.GetPrimAtPath("/World/Instance/Box").IsInstanceProxy())
            input_stage = None

            expected_messages = [
                "Prim still has physics schemas: /World/Instance/Box",
                "Failed to verify the wper layer",
            ]
            with utils.ExpectMessage(self, expected_messages, partial_string_match=True):
                result = get_physx_pvd_interface().wpd_to_usd_wper_with_layer_creation(
                    wpd_path,
                    input_path.as_posix(),
                    temp_path.as_posix() + "/",
                    "result.usda",
                    0.0,
                    0.0,
                    True,
                    True,
                )

            self.assertFalse(result)

    async def test_wpd_wper_with_layer_creation(self):

        omni_data_path = carb.tokens.get_tokens_interface().resolve("${omni_data}")
        #print(f"omni_data_path: {omni_data_path}")

        physxPvdInterface = get_physx_pvd_interface()
        
        scene_setup_start = time.time()

        outputDir = str(Path(omni_data_path).joinpath("omnipvd_output"))
        outputDir = outputDir.replace("\\", "/")  # Normalize path separators
        if not outputDir.endswith("/"):
            outputDir += "/"  # Ensure path ends with forward slash
        os.makedirs(outputDir, exist_ok=True)  # Ensure directory exists
        #print(f"Output directory: {outputDir}")
        
        settings = carb.settings.get_settings()
        # First set the recording directory
        settings.set("/persistent/physics/omniPvdWpdRecordingDirectory", outputDir)
        # Then enable recording
        settings.set("/physics/omniPvdOutputEnabled", True)

        fileType = "usda"

        

        # Debug prints
        #print(f"Recording directory set to: {outputDir}")
        #print(f"Recording enabled: {settings.get('/physics/omniPvdOutputEnabled')}")
        #print(f"Recording directory from settings: {settings.get('/persistent/physics/omniPvdWpdRecordingDirectory')}")

        # Create a simulation stage and save it to disk
        stagePath = str(Path(outputDir).joinpath("stage_simulation." + fileType))
        stagePath = stagePath.replace("\\", "/")
        stage = get_or_create_stage(stagePath)

        # Create some metadata in the stage root layer
        stage.GetRootLayer().customLayerData= {"test": "test"}

        # Add a prim into the root layer of the stage

        

        # Create a simulation layer and save it to disk
        simulationLayerPath = str(Path(outputDir).joinpath("layer_simulation." + fileType))
        simulationLayerPath = simulationLayerPath.replace("\\", "/")
        simulationLayer = Sdf.Layer.CreateNew(simulationLayerPath)        
        # Add simulation layer to stage's layer stack
        stage.GetRootLayer().subLayerPaths.append(simulationLayerPath)

        UsdGeom.SetStageUpAxis(stage, UsdGeom.Tokens.y)
        UsdGeom.SetStageMetersPerUnit(stage, 0.01)

        stage.SetEditTarget(stage.GetRootLayer())
        setup_env_2(stage, 1, Gf.Vec3d(0, 0, 0))

        # Set edit target to simulation layer
        stage.SetEditTarget(simulationLayer)

        # Create the physics scene
        scene = UsdPhysics.Scene.Define(stage, "/physicsScene")
        scene.CreateGravityDirectionAttr().Set(Gf.Vec3f(0.0, -1.0, 0.0))
        scene.CreateGravityMagnitudeAttr().Set(981.0)

        physxSceneAPI = PhysxSchema.PhysxSceneAPI.Apply(scene.GetPrim())

        # The following numbers are enough for a 4k env scene
        physxSceneAPI.CreateGpuTotalAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuFoundLostPairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuCollisionStackSizeAttr().Set(8 * 64 * 1024 * 1024)
        physxSceneAPI.CreateGpuFoundLostAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidPatchCountAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidContactCountAttr().Set(500000)
        
        # Create a ground plane
        ground = physicsUtils.add_ground_plane(
            stage, 
            "/World/ground",
            axis=UsdGeom.Tokens.y,
            size=1000,
            position=Gf.Vec3d(0, 0, 0),
            color=[0.5, 0.5, 0.5]
        )

        # Create envs
        side_length = 10
        for x in range(side_length):
            for z in range(side_length):
                envID = x*side_length + z + 1
                setup_env(stage, envID, Gf.Vec3d(x*30.0, 0, z*30.0))
                create_rope_articulation(stage, envID, Gf.Vec3f(x*30, 5.0, z*30))


        scene_setup_stop = time.time()

        sim_start = time.time()

        

        # Attach the stage to the context
        cache = UsdUtils.StageCache.Get()
        stage_id = cache.Insert(stage).ToLongInt()
        omni.usd.get_context().attach_stage_with_callback(stage_id=stage_id, on_finish_fn=lambda success, message: None)
        
        

        # Attach to physics simulation
        from omni.physx import get_physx_simulation_interface
        physx = get_physx_simulation_interface()

        physx.attach_stage(stage_id)
        
        
        # Simulate for 10 steps at 60fps
        for i in range(10):
            physx.simulate(1.0/60.0, i * 1.0/60.0)
            physx.fetch_results()
            await omni.kit.app.get_app().next_update_async()

        sim_stop = time.time()
        
        physx.detach_stage()
        cache.Erase(stage)
        stage.Save()

        # detaching the stage will also close it and force the serialization of the WPD file

        recording_dir = settings.get("/persistent/physics/omniPvdWpdRecordingDirectory")
        if not recording_dir:
            self.fail("Failed to get recording directory from settings")
            
        # Debug prints for directory contents
        #print(f"Checking directory contents of: {recording_dir}")
        #print(f"Directory exists: {os.path.exists(recording_dir)}")
        #if os.path.exists(recording_dir):
        #    print(f"Directory contents: {os.listdir(recording_dir)}")
            
        # Find the most recent .wpd file in the recording directory
        import glob
        wpd_files = [f for f in glob.glob(os.path.join(recording_dir, "*.wpd")) if not f.endswith("tmp.wpd")]
        #print(f"Found WPD files: {wpd_files}")
        if not wpd_files:
            self.fail("No WPD files found in recording directory")
            
        # Get the most recent file
        inputWpdPath = max(wpd_files, key=os.path.getctime)
        #print(f"Using most recent WPD file: {inputWpdPath}")

        # Set the output stage filename
        stageFilename = "stage_wper.usda"

        # Test with the recorded time range
        startTime = 0.0
        stopTime = 0.0  # Match the simulation duration

        verifyWperLayer = True

        wpd_start = time.time()

        # Call the function
        result = physxPvdInterface.wpd_to_usd_wper_with_layer_creation(
            inputWpdPath, stagePath, outputDir, stageFilename, startTime, stopTime, True, verifyWperLayer)
        
        wpd_stop = time.time()

        # Verify the result
        self.assertTrue(result)

        # Verify the output files exist
        outputStagePath = Path(outputDir) / stageFilename
        layer_wper_file = "layer_wper." + fileType
        outputWperPath = Path(outputDir) / layer_wper_file
        
        self.assertTrue(outputStagePath.exists(), f"Output stage file not found: {outputStagePath}")
        self.assertTrue(outputWperPath.exists(), f"Output wper file not found: {outputWperPath}")

        # Clean up USD resources
        stage = None
        simulationLayer = None
        
        # Clean up PhysX resources
        physx = None
        
        # Disable recording
        settings.set("/physics/omniPvdOutputEnabled", False)
        
        #print(f"scene_setup_stop - scene_setup_start: {scene_setup_stop - scene_setup_start}, sim_stop - sim_start: {sim_stop - sim_start}, wpd_stop - wpd_start: {wpd_stop - wpd_start}")

        omni.usd.get_context().new_stage()

        return

        # Return from this function at this point if you would like to inspect the input and output files
        # Clean up temporary files
        if os.path.exists(stagePath):
            os.remwpe(stagePath)
        if os.path.exists(simulationLayerPath):
            os.remwpe(simulationLayerPath)
        if os.path.exists(outputStagePath):
            os.remwpe(outputStagePath)
        if os.path.exists(outputWperPath):
            os.remwpe(outputWperPath)
        if os.path.exists(inputWpdPath):
            os.remwpe(inputWpdPath)
        if os.path.exists(os.path.join(recording_dir, "tmp.wpd")):
            os.remwpe(os.path.join(recording_dir, "tmp.wpd"))


    async def test_wpd_recording_with_directory_creation(self):

        # This test is to verify that the WPD recording directory is created and that the WPD file is written to it
        physxPvdInterface = get_physx_pvd_interface()

        # Get the omni_data path
        omni_data_path = carb.tokens.get_tokens_interface().resolve("${omni_data}")
        outputDir = str(Path(omni_data_path).joinpath("omnipvd_output"))
        outputDir = outputDir.replace("\\", "/")  # Normalize path separators
        if not outputDir.endswith("/"):
            outputDir += "/"  # Ensure path ends with forward slash
        os.makedirs(outputDir, exist_ok=True)  # Ensure directory exists

        # Intentionally don't create the sub directories here,
        # instead test that the WPD file is written to the sub directories
        outputDir = str(Path(outputDir).joinpath("sub_dir_1/sub_dir_2"))

        # Set the recording directory and enable recording
        settings = carb.settings.get_settings()
        settings.set("/persistent/physics/omniPvdWpdRecordingDirectory", outputDir)
        settings.set("/physics/omniPvdOutputEnabled", True)

        # Create a simulation stage and save it to disk
        stagePath = str(Path(outputDir).joinpath("stage_simulation.usda"))
        stagePath = stagePath.replace("\\", "/")
        stage = get_or_create_stage(stagePath)

        scene = UsdPhysics.Scene.Define(stage, "/physicsScene")
        scene.CreateGravityDirectionAttr().Set(Gf.Vec3f(0.0, -1.0, 0.0))
        scene.CreateGravityMagnitudeAttr().Set(981.0)

        physxSceneAPI = PhysxSchema.PhysxSceneAPI.Apply(scene.GetPrim())

        # The following numbers are enough for a 4k env scene
        physxSceneAPI.CreateGpuTotalAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuFoundLostPairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuCollisionStackSizeAttr().Set(8 * 64 * 1024 * 1024)
        physxSceneAPI.CreateGpuFoundLostAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidPatchCountAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidContactCountAttr().Set(500000)
        
        # Create a ground plane
        ground = physicsUtils.add_ground_plane(
            stage, 
            "/World/ground",
            axis=UsdGeom.Tokens.y,
            size=1000,
            position=Gf.Vec3d(0, 0, 0),
            color=[0.5, 0.5, 0.5]
        )

        # Create envs
        side_length = 4
        for x in range(side_length):
            for z in range(side_length):
                envID = x*side_length + z + 1
                setup_env(stage, envID, Gf.Vec3d(x*30.0, 0, z*30.0))
                create_rope_articulation(stage, envID, Gf.Vec3f(x*30, 5.0, z*30))


        # Attach the stage to the context
        cache = UsdUtils.StageCache.Get()
        stage_id = cache.Insert(stage).ToLongInt()
        omni.usd.get_context().attach_stage_with_callback(stage_id=stage_id, on_finish_fn=lambda success, message: None)
        
        
        # Attach to physics simulation
        from omni.physx import get_physx_simulation_interface
        physx = get_physx_simulation_interface()

        physx.attach_stage(stage_id)
                
        for i in range(10):
            physx.simulate(1.0/60.0, i * 1.0/60.0)
            # the line below creates error spews related to a missing camera Prim
            #physx.fetch_results()
        
        physx.detach_stage()
        cache.Erase(stage)
        stage.Save()

        # detaching the stage will also close it and force the serialization of the WPD file

        recording_dir = settings.get("/persistent/physics/omniPvdWpdRecordingDirectory")
        if not recording_dir:
            self.fail("Failed to get recording directory from settings")

        if not os.path.exists(recording_dir):
            self.fail("Recording directory does not exist")
            
        # Find the most recent .wpd file in the recording directory
        import glob
        wpd_files = [f for f in glob.glob(os.path.join(recording_dir, "*.wpd")) if not f.endswith("tmp.wpd")]
        #print(f"Found WPD files: {wpd_files}")
        if not wpd_files:
            self.fail("No WPD files found in recording directory")

        # Clean up USD resources
        stage = None
        simulationLayer = None
        
        # Clean up PhysX resources
        physx = None
        
        # Disable recording
        settings.set("/physics/omniPvdOutputEnabled", False)            

    async def test_window(self):
        PhysxPvdExtension.instance._menu.show_window()

    async def test_omniusd_to_physxusd(self):

        filePath2 = str(Path(__file__).parent.parent.parent.parent.parent.joinpath("data/various_omnipvd_usd/stage.usda"))

        # Load the stage to be the active stage
        omni.usd.get_context().open_stage(filePath2)
        
        # Convert to PhysX USD, but as a stage in memory for the destination
        toPhysxUSDConverter = ConvertOmniPvdToPhysXUSD()

        outputStage = toPhysxUSDConverter.convert("", True)
        self.assertTrue(outputStage != None)
        self.assertTrue(outputStage.GetPrimAtPath("/rigiddynamic/PxActor_1_World_boxActor"))

        outputStage = None

        toPhysxUSDConverter = None

    @unittest.skip("OMPE-105118: updated omni.physx.pvd binary dependency starts in 110.4")
    async def test_wpd_bake_particles_and_rigid_bodies(self):
        """Test WPD baking with both particles and rigid bodies in the scene.
        Particles are only created and verified when a GPU is present."""

        omni_data_path = carb.tokens.get_tokens_interface().resolve("${omni_data}")

        physxPvdInterface = get_physx_pvd_interface()

        # Check if a GPU is available for particle simulation
        has_gpu = get_physx_foundation_interface().cuda_device_check()

        outputDir = str(Path(omni_data_path).joinpath("omnipvd_output_particles"))
        outputDir = outputDir.replace("\\", "/")
        if not outputDir.endswith("/"):
            outputDir += "/"
        os.makedirs(outputDir, exist_ok=True)

        settings = carb.settings.get_settings()
        settings.set("/persistent/physics/omniPvdWpdRecordingDirectory", outputDir)
        settings.set("/physics/omniPvdOutputEnabled", True)

        # Wait for the OmniPvd setting to take effect
        await omni.kit.app.get_app().next_update_async()

        fileType = "usda"

        # Create a simulation stage and save it to disk
        stagePath = str(Path(outputDir).joinpath("stage_particles_rigid." + fileType))
        stagePath = stagePath.replace("\\", "/")
        stage = get_or_create_stage(stagePath)

        # Create a simulation layer (following the pattern from test_wpd_wper_with_layer_creation)
        simulationLayerPath = str(Path(outputDir).joinpath("layer_simulation_particles." + fileType))
        simulationLayerPath = simulationLayerPath.replace("\\", "/")
        simulationLayer = Sdf.Layer.CreateNew(simulationLayerPath)
        stage.GetRootLayer().subLayerPaths.append(simulationLayerPath)

        UsdGeom.SetStageUpAxis(stage, UsdGeom.Tokens.y)
        UsdGeom.SetStageMetersPerUnit(stage, 0.01)

        # Create rigid bodies on the root layer (following working test pattern)
        stage.SetEditTarget(stage.GetRootLayer())
        setup_env_2(stage, 1, Gf.Vec3d(0, 0, 0))

        # Set edit target to simulation layer for physics scene and particles
        stage.SetEditTarget(simulationLayer)

        # Create the physics scene
        scene = UsdPhysics.Scene.Define(stage, "/physicsScene")
        scene.CreateGravityDirectionAttr().Set(Gf.Vec3f(0.0, -1.0, 0.0))
        scene.CreateGravityMagnitudeAttr().Set(981.0)

        physxSceneAPI = PhysxSchema.PhysxSceneAPI.Apply(scene.GetPrim())
        # Enable GPU dynamics only if a GPU is present (required for particle simulation)
        if has_gpu:
            physxSceneAPI.CreateEnableGPUDynamicsAttr().Set(True)
        physxSceneAPI.CreateGpuTotalAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuFoundLostPairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuCollisionStackSizeAttr().Set(8 * 64 * 1024 * 1024)
        physxSceneAPI.CreateGpuFoundLostAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidPatchCountAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidContactCountAttr().Set(500000)

        # Create a ground plane
        ground = physicsUtils.add_ground_plane(
            stage,
            "/World/ground",
            axis=UsdGeom.Tokens.y,
            size=1000,
            position=Gf.Vec3d(0, 0, 0),
            color=[0.5, 0.5, 0.5]
        )

        # Create some rigid bodies and articulations on simulation layer (like working test)
        setup_env(stage, 1, Gf.Vec3d(0, 0, 0))
        create_rope_articulation(stage, 1, Gf.Vec3f(0, 5.0, 0))

        ################################################################################
        # Create particle system and particles (only if GPU is present)
        ################################################################################
        if has_gpu:
            particle_system_path = Sdf.Path("/World/particleSystem")
            particleUtils.add_physx_particle_system(
                stage=stage,
                particle_system_path=particle_system_path,
                simulation_owner=scene.GetPath(),
                contact_offset=0.3,
                rest_offset=0.0,
                particle_contact_offset=0.2,
                solid_rest_offset=0.0,
                fluid_rest_offset=0.1,
                solver_position_iterations=4,
            )

            # Create PBD material for particles
            pbd_material_path = Sdf.Path("/World/PBDMaterial")
            particleUtils.add_pbd_particle_material(
                stage=stage,
                path=pbd_material_path,
                friction=0.1,
                viscosity=0.0,
                density=1000.0,
            )

            # Apply material to particle system
            particle_system_prim = stage.GetPrimAtPath(particle_system_path)
            physicsUtils.add_physics_material_to_prim(stage, particle_system_prim, pbd_material_path)

            # Create particle positions in a small grid
            particle_spacing = 0.2
            dim_x, dim_y, dim_z = 4, 4, 4  # Small 4x4x4 grid = 64 particles
            lower = Gf.Vec3f(-5.0, 8.0, 0.0)  # Starting position abwpe ground

            positions_list, velocities_list = particleUtils.create_particles_grid(
                lower, particle_spacing, dim_x, dim_y, dim_z
            )
            widths_list = [particle_spacing * 0.5] * len(positions_list)

            # Create particle set
            particle_set_path = Sdf.Path("/World/particleSet")
            particleUtils.add_physx_particleset_points(
                stage=stage,
                path=particle_set_path,
                positions_list=positions_list,
                velocities_list=velocities_list,
                widths_list=widths_list,
                particle_system_path=particle_system_path,
                self_collision=True,
                fluid=True,
                particle_group=0,
                particle_mass=1.0,
                density=1000.0,
            )

        ################################################################################
        # Run simulation
        ################################################################################
        cache = UsdUtils.StageCache.Get()
        stage_id = cache.Insert(stage).ToLongInt()
        omni.usd.get_context().attach_stage_with_callback(stage_id=stage_id, on_finish_fn=lambda success, message: None)

        from omni.physx import get_physx_simulation_interface
        physx = get_physx_simulation_interface()

        physx.attach_stage(stage_id)

        # Wait for physics to fully initialize (important for GPU particle data sync flag)
        await omni.kit.app.get_app().next_update_async()

        # Simulate for several steps
        for i in range(10):
            physx.simulate(1.0/60.0, i * 1.0/60.0)
            physx.fetch_results()
            await omni.kit.app.get_app().next_update_async()

        physx.detach_stage()
        cache.Erase(stage)
        stage.Save()

        ################################################################################
        # Test WPD baking
        ################################################################################
        recording_dir = settings.get("/persistent/physics/omniPvdWpdRecordingDirectory")
        if not recording_dir:
            self.fail("Failed to get recording directory from settings")

        # Find the most recent .wpd file
        import glob
        wpd_files = [f for f in glob.glob(os.path.join(recording_dir, "*.wpd")) if not f.endswith("tmp.wpd")]
        if not wpd_files:
            self.fail("No WPD files found in recording directory")

        inputWpdPath = max(wpd_files, key=os.path.getctime)

        # Set output stage filename
        stageFilename = "stage_particles_rigid_wper.usda"

        # Test with the recorded time range
        startTime = 0.0
        stopTime = 0.0
        verifyWperLayer = True

        # Call the baking function
        result = physxPvdInterface.wpd_to_usd_wper_with_layer_creation(
            inputWpdPath, stagePath, outputDir, stageFilename, startTime, stopTime, True, verifyWperLayer)

        # Verify the result
        self.assertTrue(result, "WPD baking failed")

        # Verify the output files exist
        outputStagePath = Path(outputDir) / stageFilename
        layer_wper_file = "layer_wper." + fileType
        outputWperPath = Path(outputDir) / layer_wper_file

        self.assertTrue(outputStagePath.exists(), f"Output stage file not found: {outputStagePath}")
        self.assertTrue(outputWperPath.exists(), f"Output wper file not found: {outputWperPath}")

        # Verify the output stage can be opened and contains expected prims
        wperStage = Usd.Stage.Open(str(outputStagePath))
        self.assertTrue(wperStage, "Failed to open output stage")

        # Verify key prims exist
        self.assertTrue(wperStage.GetPrimAtPath("/World/env_1_1/Box"), "Box prim should exist")
        self.assertTrue(wperStage.GetPrimAtPath("/World/env_1_1/articulation/articulationLink0"), "Articulation link should exist")

        # Print results for user
        print("\n=== Bake Test Results ===")
        print(f"Output stage: {outputStagePath}")
        print(f"WPD file: {inputWpdPath}")

        boxPrim = wperStage.GetPrimAtPath("/World/env_1_1/Box")
        if boxPrim:
            transformAttr = boxPrim.GetAttribute("xformOp:transform")
            if transformAttr:
                print(f"Rigid body time samples: {len(transformAttr.GetTimeSamples())}")

        # Only verify particle baking results if GPU was available
        if has_gpu:
            self.assertTrue(wperStage.GetPrimAtPath("/World/particleSet"), "Particle set prim should exist")
            particleSetPrim = wperStage.GetPrimAtPath("/World/particleSet")
            if particleSetPrim:
                pointsAttr = particleSetPrim.GetAttribute("points")
                if pointsAttr:
                    print(f"Particle time samples: {len(pointsAttr.GetTimeSamples())}")
        else:
            print("GPU not available - particle baking verification skipped")
        print("=========================\n")

        wperStage = None

        # Cleanup
        stage = None
        physx = None
        settings.set("/physics/omniPvdOutputEnabled", False)

        omni.usd.get_context().new_stage()

    async def test_wpd_bake_deformable_volume(self):
        """Test WPD baking with deformable volume actors.
        Deformable volumes require GPU support."""

        omni_data_path = carb.tokens.get_tokens_interface().resolve("${omni_data}")

        physxPvdInterface = get_physx_pvd_interface()

        has_gpu = get_physx_foundation_interface().cuda_device_check()
        if not has_gpu:
            return  # Skip if no GPU — deformables require GPU dynamics

        outputDir = str(Path(omni_data_path).joinpath("omnipvd_output_deformable"))
        outputDir = outputDir.replace("\\", "/")
        if not outputDir.endswith("/"):
            outputDir += "/"
        os.makedirs(outputDir, exist_ok=True)

        settings = carb.settings.get_settings()
        settings.set("/persistent/physics/omniPvdWpdRecordingDirectory", outputDir)
        settings.set("/physics/omniPvdOutputEnabled", True)

        await omni.kit.app.get_app().next_update_async()

        fileType = "usda"

        # Create simulation stage
        stagePath = str(Path(outputDir).joinpath("stage_deformable." + fileType))
        stagePath = stagePath.replace("\\", "/")
        stage = get_or_create_stage(stagePath)

        simulationLayerPath = str(Path(outputDir).joinpath("layer_simulation_deformable." + fileType))
        simulationLayerPath = simulationLayerPath.replace("\\", "/")
        simulationLayer = Sdf.Layer.CreateNew(simulationLayerPath)
        stage.GetRootLayer().subLayerPaths.append(simulationLayerPath)

        UsdGeom.SetStageUpAxis(stage, UsdGeom.Tokens.y)
        UsdGeom.SetStageMetersPerUnit(stage, 0.01)

        # Create rigid bodies on root layer
        stage.SetEditTarget(stage.GetRootLayer())
        setup_env_2(stage, 1, Gf.Vec3d(0, 0, 0))

        # Set edit target to simulation layer for physics scene and deformables
        stage.SetEditTarget(simulationLayer)

        # Create physics scene with GPU dynamics
        scene = UsdPhysics.Scene.Define(stage, "/physicsScene")
        scene.CreateGravityDirectionAttr().Set(Gf.Vec3f(0.0, -1.0, 0.0))
        scene.CreateGravityMagnitudeAttr().Set(981.0)

        physxSceneAPI = PhysxSchema.PhysxSceneAPI.Apply(scene.GetPrim())
        physxSceneAPI.CreateEnableGPUDynamicsAttr().Set(True)
        physxSceneAPI.CreateGpuTotalAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuFoundLostPairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuCollisionStackSizeAttr().Set(8 * 64 * 1024 * 1024)
        physxSceneAPI.CreateGpuFoundLostAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidPatchCountAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidContactCountAttr().Set(500000)

        # Create ground plane
        physicsUtils.add_ground_plane(
            stage,
            "/World/ground",
            axis=UsdGeom.Tokens.y,
            size=1000,
            position=Gf.Vec3d(0, 0, 0),
            color=[0.5, 0.5, 0.5]
        )

        ############################################################################
        # Create a deformable volume from a cube mesh
        ############################################################################
        deformable_root_path = "/World/deformableVolume"
        skin_mesh_path = deformable_root_path + "/skinMesh"
        sim_mesh_path = deformable_root_path + "/simMesh"

        # Create root xform for the deformable
        UsdGeom.Xform.Define(stage, deformable_root_path)
        rootPrim = stage.GetPrimAtPath(deformable_root_path)
        UsdGeom.Xformable(rootPrim).AddTranslateOp().Set(Gf.Vec3d(0.0, 5.0, 0.0))

        # Create a 3D cube skin mesh (must be a closed 3D mesh for tetrahedralization)
        cube_points = [
            Gf.Vec3f(-0.5, -0.5, -0.5), Gf.Vec3f( 0.5, -0.5, -0.5),
            Gf.Vec3f( 0.5,  0.5, -0.5), Gf.Vec3f(-0.5,  0.5, -0.5),
            Gf.Vec3f(-0.5, -0.5,  0.5), Gf.Vec3f( 0.5, -0.5,  0.5),
            Gf.Vec3f( 0.5,  0.5,  0.5), Gf.Vec3f(-0.5,  0.5,  0.5),
        ]
        cube_indices = [
            0,1,2, 0,2,3,  # -Z face
            4,6,5, 4,7,6,  # +Z face
            0,5,1, 0,4,5,  # -Y face
            2,7,3, 2,6,7,  # +Y face
            0,3,7, 0,7,4,  # -X face
            1,5,6, 1,6,2,  # +X face
        ]
        skinMesh = UsdGeom.Mesh.Define(stage, skin_mesh_path)
        skinMesh.GetPointsAttr().Set(cube_points)
        skinMesh.GetFaceVertexCountsAttr().Set([3] * 12)
        skinMesh.GetFaceVertexIndicesAttr().Set(cube_indices)

        # Create auto volume deformable hierarchy
        success = deformableUtils.create_auto_volume_deformable_hierarchy(
            stage,
            root_prim_path=deformable_root_path,
            simulation_tetmesh_path=sim_mesh_path,
            collision_tetmesh_path=sim_mesh_path,
            cooking_src_mesh_path=skin_mesh_path,
            simulation_hex_mesh_enabled=False,
            cooking_src_simplification_enabled=True,
            set_visibility_with_guide_purpose=False
        )
        self.assertTrue(success, "Failed to create deformable volume hierarchy")

        # Add deformable material
        deformableUtils.add_deformable_material(
            stage,
            deformable_root_path + "/material",
            youngs_modulus=1.0e+5,
            poissons_ratio=0.3
        )

        ############################################################################
        # Run simulation
        ############################################################################
        cache = UsdUtils.StageCache.Get()
        stage_id = cache.Insert(stage).ToLongInt()
        omni.usd.get_context().attach_stage_with_callback(stage_id=stage_id, on_finish_fn=lambda success, message: None)

        from omni.physx import get_physx_simulation_interface
        physx = get_physx_simulation_interface()
        physx.attach_stage(stage_id)

        await omni.kit.app.get_app().next_update_async()

        for i in range(10):
            physx.simulate(1.0/60.0, i * 1.0/60.0)
            physx.fetch_results()
            await omni.kit.app.get_app().next_update_async()

        physx.detach_stage()
        cache.Erase(stage)
        stage.Save()

        ############################################################################
        # Test WPD baking — verify the deformable appears in the output
        ############################################################################
        recording_dir = settings.get("/persistent/physics/omniPvdWpdRecordingDirectory")
        if not recording_dir:
            self.fail("Failed to get recording directory from settings")

        import glob
        wpd_files = [f for f in glob.glob(os.path.join(recording_dir, "*.wpd")) if not f.endswith("tmp.wpd")]
        if not wpd_files:
            self.fail("No WPD files found in recording directory")

        inputWpdPath = max(wpd_files, key=os.path.getctime)

        stageFilename = "stage_deformable_wper.usda"

        result = physxPvdInterface.wpd_to_usd_wper_with_layer_creation(
            inputWpdPath, stagePath, outputDir, stageFilename, 0.0, 0.0, True, True)

        self.assertTrue(result, "WPD baking failed for deformable scene")

        outputStagePath = Path(outputDir) / stageFilename
        self.assertTrue(outputStagePath.exists(), f"Output stage file not found: {outputStagePath}")

        # Open the output stage and verify deformable mesh has proper topology
        wperStage = Usd.Stage.Open(str(outputStagePath))
        self.assertTrue(wperStage, "Failed to open output stage")

        # Find the deformable mesh prim — it should be the skin mesh with wper data
        skinMeshPrim = wperStage.GetPrimAtPath("/World/deformableVolume/skinMesh")
        if skinMeshPrim:
            mesh = UsdGeom.Mesh(skinMeshPrim)
            if mesh:
                pointsAttr = mesh.GetPointsAttr()
                faceVertexCountsAttr = mesh.GetFaceVertexCountsAttr()
                faceVertexIndicesAttr = mesh.GetFaceVertexIndicesAttr()

                # Verify animated points exist
                if pointsAttr:
                    timeSamples = pointsAttr.GetTimeSamples()
                    print(f"Deformable mesh time samples: {len(timeSamples)}")
                    self.assertTrue(len(timeSamples) > 0, "Deformable mesh should have animated points")

                # Verify mesh topology was baked (from collisionMeshTriangleIndices)
                if faceVertexCountsAttr and faceVertexCountsAttr.Get():
                    counts = faceVertexCountsAttr.Get()
                    print(f"Deformable mesh face count: {len(counts)}")
                    self.assertTrue(len(counts) > 0, "Deformable mesh should have face vertex counts")
                    # All faces should be triangles
                    for c in counts:
                        self.assertEqual(c, 3, "All deformable mesh faces should be triangles")

                if faceVertexIndicesAttr and faceVertexIndicesAttr.Get():
                    indices = faceVertexIndicesAttr.Get()
                    print(f"Deformable mesh index count: {len(indices)}")
                    self.assertTrue(len(indices) > 0, "Deformable mesh should have face vertex indices")

        print("\n=== Deformable Bake Test Results ===")
        print(f"Output stage: {outputStagePath}")
        print(f"WPD file: {inputWpdPath}")
        print("====================================\n")

        wperStage = None

        # Cleanup
        stage = None
        simulationLayer = None
        physx = None
        settings.set("/physics/omniPvdOutputEnabled", False)

        omni.usd.get_context().new_stage()

    async def test_wpd_wper_with_deformable_volume(self):
        """Test WPD wper layer creation with deformable volumes.
        Verifies that deformable mesh positions are baked as USD wpers."""

        omni_data_path = carb.tokens.get_tokens_interface().resolve("${omni_data}")

        physxPvdInterface = get_physx_pvd_interface()

        has_gpu = get_physx_foundation_interface().cuda_device_check()
        if not has_gpu:
            return  # Skip if no GPU — deformables require GPU dynamics

        outputDir = str(Path(omni_data_path).joinpath("omnipvd_output_deformable_wper"))
        outputDir = outputDir.replace("\\", "/")
        if not outputDir.endswith("/"):
            outputDir += "/"
        os.makedirs(outputDir, exist_ok=True)

        settings = carb.settings.get_settings()
        settings.set("/persistent/physics/omniPvdWpdRecordingDirectory", outputDir)
        settings.set("/physics/omniPvdOutputEnabled", True)

        await omni.kit.app.get_app().next_update_async()

        fileType = "usda"

        # Create simulation stage
        stagePath = str(Path(outputDir).joinpath("stage_deformable_wper." + fileType))
        stagePath = stagePath.replace("\\", "/")
        stage = get_or_create_stage(stagePath)

        simulationLayerPath = str(Path(outputDir).joinpath("layer_simulation_deformable_wper." + fileType))
        simulationLayerPath = simulationLayerPath.replace("\\", "/")
        simulationLayer = Sdf.Layer.CreateNew(simulationLayerPath)
        stage.GetRootLayer().subLayerPaths.append(simulationLayerPath)

        UsdGeom.SetStageUpAxis(stage, UsdGeom.Tokens.y)
        UsdGeom.SetStageMetersPerUnit(stage, 0.01)

        # Create rigid bodies on root layer
        stage.SetEditTarget(stage.GetRootLayer())
        setup_env_2(stage, 1, Gf.Vec3d(0, 0, 0))

        # Set edit target to simulation layer
        stage.SetEditTarget(simulationLayer)

        # Create physics scene with GPU dynamics
        scene = UsdPhysics.Scene.Define(stage, "/physicsScene")
        scene.CreateGravityDirectionAttr().Set(Gf.Vec3f(0.0, -1.0, 0.0))
        scene.CreateGravityMagnitudeAttr().Set(981.0)

        physxSceneAPI = PhysxSchema.PhysxSceneAPI.Apply(scene.GetPrim())
        physxSceneAPI.CreateEnableGPUDynamicsAttr().Set(True)
        physxSceneAPI.CreateGpuTotalAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuFoundLostPairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuCollisionStackSizeAttr().Set(8 * 64 * 1024 * 1024)
        physxSceneAPI.CreateGpuFoundLostAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidPatchCountAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidContactCountAttr().Set(500000)

        # Create ground plane
        physicsUtils.add_ground_plane(
            stage,
            "/World/ground",
            axis=UsdGeom.Tokens.y,
            size=1000,
            position=Gf.Vec3d(0, 0, 0),
            color=[0.5, 0.5, 0.5]
        )

        # Create a deformable volume
        deformable_root_path = "/World/deformableVolume"
        skin_mesh_path = deformable_root_path + "/skinMesh"
        sim_mesh_path = deformable_root_path + "/simMesh"

        UsdGeom.Xform.Define(stage, deformable_root_path)
        rootPrim = stage.GetPrimAtPath(deformable_root_path)
        UsdGeom.Xformable(rootPrim).AddTranslateOp().Set(Gf.Vec3d(0.0, 5.0, 0.0))

        cube_points = [
            Gf.Vec3f(-0.5, -0.5, -0.5), Gf.Vec3f( 0.5, -0.5, -0.5),
            Gf.Vec3f( 0.5,  0.5, -0.5), Gf.Vec3f(-0.5,  0.5, -0.5),
            Gf.Vec3f(-0.5, -0.5,  0.5), Gf.Vec3f( 0.5, -0.5,  0.5),
            Gf.Vec3f( 0.5,  0.5,  0.5), Gf.Vec3f(-0.5,  0.5,  0.5),
        ]
        cube_indices = [
            0,1,2, 0,2,3,
            4,6,5, 4,7,6,
            0,5,1, 0,4,5,
            2,7,3, 2,6,7,
            0,3,7, 0,7,4,
            1,5,6, 1,6,2,
        ]
        skinMesh = UsdGeom.Mesh.Define(stage, skin_mesh_path)
        skinMesh.GetPointsAttr().Set(cube_points)
        skinMesh.GetFaceVertexCountsAttr().Set([3] * 12)
        skinMesh.GetFaceVertexIndicesAttr().Set(cube_indices)

        success = deformableUtils.create_auto_volume_deformable_hierarchy(
            stage,
            root_prim_path=deformable_root_path,
            simulation_tetmesh_path=sim_mesh_path,
            collision_tetmesh_path=sim_mesh_path,
            cooking_src_mesh_path=skin_mesh_path,
            simulation_hex_mesh_enabled=False,
            cooking_src_simplification_enabled=True,
            set_visibility_with_guide_purpose=False
        )
        self.assertTrue(success, "Failed to create deformable volume hierarchy")

        deformableUtils.add_deformable_material(
            stage,
            deformable_root_path + "/material",
            youngs_modulus=1.0e+5,
            poissons_ratio=0.3
        )

        # Run simulation
        cache = UsdUtils.StageCache.Get()
        stage_id = cache.Insert(stage).ToLongInt()
        omni.usd.get_context().attach_stage_with_callback(stage_id=stage_id, on_finish_fn=lambda success, message: None)

        from omni.physx import get_physx_simulation_interface
        physx = get_physx_simulation_interface()
        physx.attach_stage(stage_id)

        await omni.kit.app.get_app().next_update_async()

        for i in range(10):
            physx.simulate(1.0/60.0, i * 1.0/60.0)
            physx.fetch_results()
            await omni.kit.app.get_app().next_update_async()

        physx.detach_stage()
        cache.Erase(stage)
        stage.Save()

        # Test WPD wper baking
        recording_dir = settings.get("/persistent/physics/omniPvdWpdRecordingDirectory")
        if not recording_dir:
            self.fail("Failed to get recording directory from settings")

        import glob
        wpd_files = [f for f in glob.glob(os.path.join(recording_dir, "*.wpd")) if not f.endswith("tmp.wpd")]
        if not wpd_files:
            self.fail("No WPD files found in recording directory")

        inputWpdPath = max(wpd_files, key=os.path.getctime)

        stageFilename = "stage_deformable_wper_result.usda"

        result = physxPvdInterface.wpd_to_usd_wper_with_layer_creation(
            inputWpdPath, stagePath, outputDir, stageFilename, 0.0, 0.0, True, True)

        self.assertTrue(result, "WPD wper baking failed for deformable scene")

        outputStagePath = Path(outputDir) / stageFilename
        self.assertTrue(outputStagePath.exists(), f"Output stage file not found: {outputStagePath}")

        # Verify the wper stage has deformable mesh data
        wperStage = Usd.Stage.Open(str(outputStagePath))
        self.assertTrue(wperStage, "Failed to open output wper stage")

        # Check that the deformable skin mesh has wper data with animated points
        skinMeshPrim = wperStage.GetPrimAtPath("/World/deformableVolume/skinMesh")
        if skinMeshPrim:
            mesh = UsdGeom.Mesh(skinMeshPrim)
            if mesh:
                pointsAttr = mesh.GetPointsAttr()
                if pointsAttr:
                    timeSamples = pointsAttr.GetTimeSamples()
                    print(f"Wper deformable mesh time samples: {len(timeSamples)}")
                    self.assertTrue(len(timeSamples) > 0, "Deformable wper should have animated points")

        # Verify rigid body wpers also work alongside deformables
        self.assertTrue(wperStage.GetPrimAtPath("/World/env_2_1/Box"), "Box prim should exist in wper stage")

        print("\n=== Deformable Wper Test Results ===")
        print(f"Output stage: {outputStagePath}")
        print(f"WPD file: {inputWpdPath}")
        print("====================================\n")

        wperStage = None
        stage = None
        simulationLayer = None
        physx = None
        settings.set("/physics/omniPvdOutputEnabled", False)

        omni.usd.get_context().new_stage()

    @staticmethod
    def _create_plane_mesh(stage, path, resolution=10, size=1.0):
        """Create a simple triangle plane mesh for surface deformable testing."""
        points = []
        indices = []
        counts = []
        half = size * 0.5
        for j in range(resolution + 1):
            for i in range(resolution + 1):
                x = -half + size * i / resolution
                z = -half + size * j / resolution
                points.append(Gf.Vec3f(x, 0.0, z))
        for j in range(resolution):
            for i in range(resolution):
                v0 = j * (resolution + 1) + i
                v1 = v0 + 1
                v2 = v0 + (resolution + 1)
                v3 = v2 + 1
                indices.extend([v0, v1, v3])
                indices.extend([v0, v3, v2])
                counts.extend([3, 3])
        mesh = UsdGeom.Mesh.Define(stage, path)
        mesh.GetPointsAttr().Set(points)
        mesh.GetFaceVertexCountsAttr().Set(counts)
        mesh.GetFaceVertexIndicesAttr().Set(indices)
        return mesh

    async def test_wpd_bake_deformable_surface(self):
        """Test WPD baking with deformable surface (cloth) actors.
        Deformable surfaces require GPU support."""

        omni_data_path = carb.tokens.get_tokens_interface().resolve("${omni_data}")

        physxPvdInterface = get_physx_pvd_interface()

        has_gpu = get_physx_foundation_interface().cuda_device_check()
        if not has_gpu:
            return  # Skip if no GPU

        outputDir = str(Path(omni_data_path).joinpath("omnipvd_output_deformable_surface"))
        outputDir = outputDir.replace("\\", "/")
        if not outputDir.endswith("/"):
            outputDir += "/"
        os.makedirs(outputDir, exist_ok=True)

        settings = carb.settings.get_settings()
        settings.set("/persistent/physics/omniPvdWpdRecordingDirectory", outputDir)
        settings.set("/physics/omniPvdOutputEnabled", True)

        await omni.kit.app.get_app().next_update_async()

        fileType = "usda"
        stagePath = str(Path(outputDir).joinpath("stage_deformable_surface." + fileType))
        stagePath = stagePath.replace("\\", "/")
        stage = get_or_create_stage(stagePath)

        simulationLayerPath = str(Path(outputDir).joinpath("layer_simulation_deformable_surface." + fileType))
        simulationLayerPath = simulationLayerPath.replace("\\", "/")
        simulationLayer = Sdf.Layer.CreateNew(simulationLayerPath)
        stage.GetRootLayer().subLayerPaths.append(simulationLayerPath)

        UsdGeom.SetStageUpAxis(stage, UsdGeom.Tokens.y)
        UsdGeom.SetStageMetersPerUnit(stage, 0.01)

        stage.SetEditTarget(simulationLayer)

        # Create physics scene with GPU dynamics
        scene = UsdPhysics.Scene.Define(stage, "/physicsScene")
        scene.CreateGravityDirectionAttr().Set(Gf.Vec3f(0.0, -1.0, 0.0))
        scene.CreateGravityMagnitudeAttr().Set(981.0)

        physxSceneAPI = PhysxSchema.PhysxSceneAPI.Apply(scene.GetPrim())
        physxSceneAPI.CreateEnableGPUDynamicsAttr().Set(True)
        physxSceneAPI.CreateGpuTotalAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuFoundLostPairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuCollisionStackSizeAttr().Set(8 * 64 * 1024 * 1024)
        physxSceneAPI.CreateGpuFoundLostAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidPatchCountAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidContactCountAttr().Set(500000)

        # Create ground plane
        physicsUtils.add_ground_plane(
            stage, "/World/ground",
            axis=UsdGeom.Tokens.y,
            size=1000,
            position=Gf.Vec3d(0, 0, 0),
            color=[0.5, 0.5, 0.5]
        )

        # Create a surface deformable from a plane mesh
        deformable_root_path = "/World/deformableSurface"
        skin_mesh_path = deformable_root_path + "/skinMesh"
        sim_mesh_path = deformable_root_path + "/simMesh"

        UsdGeom.Xform.Define(stage, deformable_root_path)
        rootPrim = stage.GetPrimAtPath(deformable_root_path)
        UsdGeom.Xformable(rootPrim).AddTranslateOp().Set(Gf.Vec3d(0.0, 5.0, 0.0))

        self._create_plane_mesh(stage, skin_mesh_path, resolution=10, size=2.0)

        success = deformableUtils.create_auto_surface_deformable_hierarchy(
            stage,
            root_prim_path=deformable_root_path,
            simulation_mesh_path=sim_mesh_path,
            cooking_src_mesh_path=skin_mesh_path,
            cooking_src_simplification_enabled=False,
            set_visibility_with_guide_purpose=False
        )
        self.assertTrue(success, "Failed to create deformable surface hierarchy")

        rootPrim.ApplyAPI("PhysxSurfaceDeformableBodyAPI")

        deformableUtils.add_deformable_material(
            stage,
            deformable_root_path + "/material",
            dynamic_friction=0.2,
            density=500.0
        )

        # Run simulation
        cache = UsdUtils.StageCache.Get()
        stage_id = cache.Insert(stage).ToLongInt()
        omni.usd.get_context().attach_stage_with_callback(stage_id=stage_id, on_finish_fn=lambda success, message: None)

        from omni.physx import get_physx_simulation_interface
        physx = get_physx_simulation_interface()
        physx.attach_stage(stage_id)

        await omni.kit.app.get_app().next_update_async()

        for i in range(10):
            physx.simulate(1.0/60.0, i * 1.0/60.0)
            physx.fetch_results()
            await omni.kit.app.get_app().next_update_async()

        physx.detach_stage()
        cache.Erase(stage)
        stage.Save()

        # Test WPD baking
        recording_dir = settings.get("/persistent/physics/omniPvdWpdRecordingDirectory")
        if not recording_dir:
            self.fail("Failed to get recording directory from settings")

        import glob
        wpd_files = [f for f in glob.glob(os.path.join(recording_dir, "*.wpd")) if not f.endswith("tmp.wpd")]
        if not wpd_files:
            self.fail("No WPD files found in recording directory")

        inputWpdPath = max(wpd_files, key=os.path.getctime)
        stageFilename = "stage_deformable_surface_bake.usda"

        result = physxPvdInterface.wpd_to_usd_wper_with_layer_creation(
            inputWpdPath, stagePath, outputDir, stageFilename, 0.0, 0.0, True, True)
        self.assertTrue(result, "WPD baking failed for deformable surface scene")

        outputStagePath = Path(outputDir) / stageFilename
        self.assertTrue(outputStagePath.exists(), f"Output stage file not found: {outputStagePath}")

        wperStage = Usd.Stage.Open(str(outputStagePath))
        self.assertTrue(wperStage, "Failed to open output stage")

        # Verify deformable surface mesh has animated points and topology
        skinMeshPrim = wperStage.GetPrimAtPath("/World/deformableSurface/skinMesh")
        if skinMeshPrim:
            mesh = UsdGeom.Mesh(skinMeshPrim)
            if mesh:
                pointsAttr = mesh.GetPointsAttr()
                if pointsAttr:
                    timeSamples = pointsAttr.GetTimeSamples()
                    print(f"Surface deformable mesh time samples: {len(timeSamples)}")
                    self.assertTrue(len(timeSamples) > 0, "Surface deformable should have animated points")

                faceVertexCountsAttr = mesh.GetFaceVertexCountsAttr()
                if faceVertexCountsAttr and faceVertexCountsAttr.Get():
                    counts = faceVertexCountsAttr.Get()
                    print(f"Surface deformable face count: {len(counts)}")
                    self.assertTrue(len(counts) > 0, "Surface deformable should have face vertex counts")
                    for c in counts:
                        self.assertEqual(c, 3, "All faces should be triangles")

        print("\n=== Surface Deformable Bake Test Results ===")
        print(f"Output stage: {outputStagePath}")
        print(f"WPD file: {inputWpdPath}")
        print("=============================================\n")

        wperStage = None
        stage = None
        simulationLayer = None
        physx = None
        settings.set("/physics/omniPvdOutputEnabled", False)

        omni.usd.get_context().new_stage()

    async def test_wpd_wper_with_deformable_surface(self):
        """Test WPD wper layer creation with deformable surfaces (cloth).
        Verifies that deformable surface mesh positions are baked as USD wpers."""

        omni_data_path = carb.tokens.get_tokens_interface().resolve("${omni_data}")

        physxPvdInterface = get_physx_pvd_interface()

        has_gpu = get_physx_foundation_interface().cuda_device_check()
        if not has_gpu:
            return  # Skip if no GPU

        outputDir = str(Path(omni_data_path).joinpath("omnipvd_output_deformable_surface_wper"))
        outputDir = outputDir.replace("\\", "/")
        if not outputDir.endswith("/"):
            outputDir += "/"
        os.makedirs(outputDir, exist_ok=True)

        settings = carb.settings.get_settings()
        settings.set("/persistent/physics/omniPvdWpdRecordingDirectory", outputDir)
        settings.set("/physics/omniPvdOutputEnabled", True)

        await omni.kit.app.get_app().next_update_async()

        fileType = "usda"
        stagePath = str(Path(outputDir).joinpath("stage_deformable_surface_wper." + fileType))
        stagePath = stagePath.replace("\\", "/")
        stage = get_or_create_stage(stagePath)

        simulationLayerPath = str(Path(outputDir).joinpath("layer_simulation_deformable_surface_wper." + fileType))
        simulationLayerPath = simulationLayerPath.replace("\\", "/")
        simulationLayer = Sdf.Layer.CreateNew(simulationLayerPath)
        stage.GetRootLayer().subLayerPaths.append(simulationLayerPath)

        UsdGeom.SetStageUpAxis(stage, UsdGeom.Tokens.y)
        UsdGeom.SetStageMetersPerUnit(stage, 0.01)

        # Create rigid bodies on root layer for verifying mixed scene
        stage.SetEditTarget(stage.GetRootLayer())
        setup_env_2(stage, 1, Gf.Vec3d(0, 0, 0))

        stage.SetEditTarget(simulationLayer)

        # Create physics scene with GPU dynamics
        scene = UsdPhysics.Scene.Define(stage, "/physicsScene")
        scene.CreateGravityDirectionAttr().Set(Gf.Vec3f(0.0, -1.0, 0.0))
        scene.CreateGravityMagnitudeAttr().Set(981.0)

        physxSceneAPI = PhysxSchema.PhysxSceneAPI.Apply(scene.GetPrim())
        physxSceneAPI.CreateEnableGPUDynamicsAttr().Set(True)
        physxSceneAPI.CreateGpuTotalAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuFoundLostPairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuCollisionStackSizeAttr().Set(8 * 64 * 1024 * 1024)
        physxSceneAPI.CreateGpuFoundLostAggregatePairsCapacityAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidPatchCountAttr().Set(500000)
        physxSceneAPI.CreateGpuMaxRigidContactCountAttr().Set(500000)

        # Create ground plane
        physicsUtils.add_ground_plane(
            stage, "/World/ground",
            axis=UsdGeom.Tokens.y,
            size=1000,
            position=Gf.Vec3d(0, 0, 0),
            color=[0.5, 0.5, 0.5]
        )

        # Create a surface deformable from a plane mesh
        deformable_root_path = "/World/deformableSurface"
        skin_mesh_path = deformable_root_path + "/skinMesh"
        sim_mesh_path = deformable_root_path + "/simMesh"

        UsdGeom.Xform.Define(stage, deformable_root_path)
        rootPrim = stage.GetPrimAtPath(deformable_root_path)
        UsdGeom.Xformable(rootPrim).AddTranslateOp().Set(Gf.Vec3d(0.0, 5.0, 0.0))

        self._create_plane_mesh(stage, skin_mesh_path, resolution=10, size=2.0)

        success = deformableUtils.create_auto_surface_deformable_hierarchy(
            stage,
            root_prim_path=deformable_root_path,
            simulation_mesh_path=sim_mesh_path,
            cooking_src_mesh_path=skin_mesh_path,
            cooking_src_simplification_enabled=False,
            set_visibility_with_guide_purpose=False
        )
        self.assertTrue(success, "Failed to create deformable surface hierarchy")

        rootPrim.ApplyAPI("PhysxSurfaceDeformableBodyAPI")

        deformableUtils.add_deformable_material(
            stage,
            deformable_root_path + "/material",
            dynamic_friction=0.2,
            density=500.0
        )

        # Run simulation
        cache = UsdUtils.StageCache.Get()
        stage_id = cache.Insert(stage).ToLongInt()
        omni.usd.get_context().attach_stage_with_callback(stage_id=stage_id, on_finish_fn=lambda success, message: None)

        from omni.physx import get_physx_simulation_interface
        physx = get_physx_simulation_interface()
        physx.attach_stage(stage_id)

        await omni.kit.app.get_app().next_update_async()

        for i in range(10):
            physx.simulate(1.0/60.0, i * 1.0/60.0)
            physx.fetch_results()
            await omni.kit.app.get_app().next_update_async()

        physx.detach_stage()
        cache.Erase(stage)
        stage.Save()

        # Test WPD wper baking
        recording_dir = settings.get("/persistent/physics/omniPvdWpdRecordingDirectory")
        if not recording_dir:
            self.fail("Failed to get recording directory from settings")

        import glob
        wpd_files = [f for f in glob.glob(os.path.join(recording_dir, "*.wpd")) if not f.endswith("tmp.wpd")]
        if not wpd_files:
            self.fail("No WPD files found in recording directory")

        inputWpdPath = max(wpd_files, key=os.path.getctime)
        stageFilename = "stage_deformable_surface_wper_result.usda"

        result = physxPvdInterface.wpd_to_usd_wper_with_layer_creation(
            inputWpdPath, stagePath, outputDir, stageFilename, 0.0, 0.0, True, True)
        self.assertTrue(result, "WPD wper baking failed for deformable surface scene")

        outputStagePath = Path(outputDir) / stageFilename
        self.assertTrue(outputStagePath.exists(), f"Output stage file not found: {outputStagePath}")

        wperStage = Usd.Stage.Open(str(outputStagePath))
        self.assertTrue(wperStage, "Failed to open output wper stage")

        # Check that the deformable skin mesh has wper data with animated points
        skinMeshPrim = wperStage.GetPrimAtPath("/World/deformableSurface/skinMesh")
        if skinMeshPrim:
            mesh = UsdGeom.Mesh(skinMeshPrim)
            if mesh:
                pointsAttr = mesh.GetPointsAttr()
                if pointsAttr:
                    timeSamples = pointsAttr.GetTimeSamples()
                    print(f"Wper surface deformable mesh time samples: {len(timeSamples)}")
                    self.assertTrue(len(timeSamples) > 0, "Surface deformable wper should have animated points")

        # Verify rigid body wpers also work alongside surface deformables
        self.assertTrue(wperStage.GetPrimAtPath("/World/env_2_1/Box"), "Box prim should exist in wper stage")

        print("\n=== Surface Deformable Wper Test Results ===")
        print(f"Output stage: {outputStagePath}")
        print(f"WPD file: {inputWpdPath}")
        print("=============================================\n")

        wperStage = None
        stage = None
        simulationLayer = None
        physx = None
        settings.set("/physics/omniPvdOutputEnabled", False)

        omni.usd.get_context().new_stage()
