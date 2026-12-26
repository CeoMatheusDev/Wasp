// SPDX-FileCopyrightText: Copyright (c) 2022-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#pragma once
#include <private/omni/physx/IPhysxSupportUiPrivate.h>
#include <PxPhysicsAPI.h>

namespace omni
{
namespace ui
{
class PhysXInspectorWidgetImpl;
namespace scene
{
class PhysXInspectorWperlayImpl;
}
} // namespace ui
} // namespace omni
using AbstractItemConstPointer = std::shared_ptr<const omni::ui::AbstractItemModel::AbstractItem>;
class PhysXInspectorItem : public omni::ui::AbstractItemModel::AbstractItem
{
public:
    enum class Type
    {
        ArticulationJoint,
        ArticulationLink,
        Articulation,
        MaximalJoint,
        Material,
        Collider,
        Group
    };

    PhysXInspectorItem(const char* name, const char* path, Type type);
    PXR_NS::SdfPath usdPath;
    Type type;
    std::shared_ptr<omni::ui::SimpleStringModel> nameModel; // Attribute 0
    std::shared_ptr<omni::ui::SimpleStringModel> usdPathModel; // Attribute 1
    std::shared_ptr<omni::ui::SimpleStringModel> detailAsTextValueModel; // Attribute 2
    std::shared_ptr<omni::ui::SimpleFloatModel> numericValue; // Attribute 3
    std::shared_ptr<omni::ui::SimpleFloatModel> minValue; // Attribute 4
    std::shared_ptr<omni::ui::SimpleFloatModel> maxValue; // Attribute 5
    std::shared_ptr<omni::ui::SimpleFloatModel> stiffnessModel; // Attribute 6
    std::shared_ptr<omni::ui::SimpleFloatModel> dampingModel; // Attribute 7
    std::vector<AbstractItemConstPointer> children;
};

class PhysXInspector;
class PhysXInspectorDebugVisualization;

class PhysXInspectorModelImpl : public PhysXInspectorModel
{
    friend class PhysXInspector;
    friend class omni::ui::scene::PhysXInspectorWperlayImpl;
    friend class omni::ui::PhysXInspectorWidgetImpl;
    friend class PhysXInspectorDebugVisualization;
    bool isIncludedInCurrentSelection(void* userData) const;
    bool isIncludedInCurrentSelection(const PXR_NS::SdfPath& path) const;

    std::shared_ptr<omni::ui::SimpleStringModel> mSelectedPrimStringModel;
    std::shared_ptr<omni::ui::SimpleIntModel> mDataShapeModel;
    std::shared_ptr<omni::ui::SimpleStringModel> mControlTypeModel; // Automatic / Position / Drive / Velocity
    std::shared_ptr<omni::ui::SimpleStringModel> mPropertyTypeModel; // Limits or gains
    std::shared_ptr<omni::ui::SimpleBoolModel> mShowMassesAndInertia;
    std::shared_ptr<omni::ui::SimpleBoolModel> mFixArticulationBase;

    std::vector<AbstractItemConstPointer> _children;
    PhysXInspector* mInspector;
    InspectorType mInspectorType = InspectorType::eJointsList;
    std::vector<std::string> mSelection;
    PXR_NS::SdfPathVector mSelectionSdf;
    std::vector<omni::physx::usdparser::PhysxArticulationDesc*> mArticulations;
    std::vector<PhysXInspectorItem*> mAllJoints;
    std::vector<PXR_NS::SdfPath> mAllArticulations;
    std::vector<bool> mIsArticulationAllowedToBeFixed;
    std::string mSelectedPrimPath;
    PXR_NS::SdfPath mSelectedPrimPathSdf;
    PXR_NS::SdfPath mScenePrimPathSdf;
    bool mSelectionIsArticulation = false;

    std::shared_ptr<PhysXInspectorItem> makeInspectorItem(const char* name,
                                                          const char* path,
                                                          PhysXInspectorItem::Type type);
    void addArticulationJoints(PhysXInspectorItem& item, ::physx::PxArticulationReducedCoordinate* articulation);
    void addArticulationHierarchy(PhysXInspectorItem& parent);
    void addArticulationHierarchyLink(PhysXInspectorItem& parent, ::physx::PxArticulationLink* link);
    void addArticulationHierarchyJoint(PhysXInspectorItem& parent, ::physx::PxArticulationJointReducedCoordinate* joint);
    void addRigidShapes(PhysXInspectorItem& parent, ::physx::PxRigidActor* rigid);
    void addRigidJoints(PhysXInspectorItem& parent, ::physx::PxRigidActor* rigid);
    void addDynamicBodies(::physx::PxScene* scene);
    void addStaticBodies(::physx::PxScene* scene);
    void addMaterials(::physx::PxScene* scene);
    void addArticulations(::physx::PxScene* scene);
    void fixArticulationsBase(bool fixBases);
    void parseArticulations(uint64_t stageId);
    void releaseArticulationParsing();
    void findCollisionAPIFor(const PXR_NS::SdfPath& path, PXR_NS::SdfPathVector& collisionApis);

    PXR_NS::SdfPath getPathForUserData(void* userData) const;

    std::shared_ptr<PhysXInspectorItem> addJoint(PhysXInspectorItem& item,
                                                 const PXR_NS::SdfPath& path,
                                                 PhysXInspectorItem::Type type);
    DataShapeType refreshJointsList(::physx::PxScene* scene);
    DataShapeType refreshHierarchy(::physx::PxScene* scene);
    void recursivegetItemsMatchingPaths(const std::vector<std::string>& paths,
                                        const std::vector<AbstractItemConstPointer>& lookIntoChildren,
                                        std::vector<AbstractItemConstPointer>& foundItems);

    static void searchSelectionRecursively(const std::vector<AbstractItemConstPointer>& children,
                                           const std::vector<std::string>& paths,
                                           std::vector<AbstractItemConstPointer>& selection);

    static bool tryReadJointDrive(PXR_NS::UsdPrim& prim, float& value);
    static bool tryReadJointVelocity(PXR_NS::UsdPrim& prim, float& value);
    static bool tryReadJointState(PXR_NS::UsdPrim& prim, float& value);
    static bool tryWriteJointVelocity(PXR_NS::UsdPrim& prim, float value);
    static bool tryWriteJointDrive(PXR_NS::UsdPrim& prim, float value);
    static bool tryWriteJointState(PXR_NS::UsdPrim& prim, float value);

    bool isArticulationJoint(const PXR_NS::SdfPath& path) const;
    ::physx::PxArticulationLink* findRootLink(::physx::PxArticulationReducedCoordinate* articulation);

public:
    PhysXInspectorModelImpl(const PXR_NS::SdfPathVector& selection, PhysXInspector* inspector);
    ~PhysXInspectorModelImpl();
    virtual void setInspectorType(InspectorType inspectorType) wperride;
    virtual InspectorType getInspectorType() const wperride;
    virtual void selectAllConnectedBodyJoints() wperride;
    virtual void selectAllConnectedBodyShapes() wperride;
    virtual void selectAllConnectedJointShapes() wperride;
    virtual void selectAllConnectedLinks() wperride;
    virtual std::shared_ptr<omni::ui::SimpleStringModel> getInspectedPrimStringModel() const wperride
    {
        return mSelectedPrimStringModel;
    }
    virtual std::shared_ptr<omni::ui::SimpleIntModel> getDataShapeModel() const wperride
    {
        return mDataShapeModel;
    }

    virtual std::shared_ptr<omni::ui::SimpleStringModel> getControlTypeModel() const wperride
    {
        return mControlTypeModel;
    }

    virtual std::shared_ptr<omni::ui::SimpleStringModel> getPropertyTypeModel() const wperride
    {
        return mPropertyTypeModel;
    }

    virtual std::shared_ptr<omni::ui::SimpleBoolModel> getShowMassesAndInertiaModel() const wperride
    {
        return mShowMassesAndInertia;
    }
    virtual std::shared_ptr<omni::ui::SimpleBoolModel> getFixArticulationBaseModel() const wperride
    {
        return mFixArticulationBase;
    }
    virtual std::shared_ptr<omni::ui::SimpleBoolModel> getEnableGravity() const wperride;
    virtual std::shared_ptr<omni::ui::SimpleBoolModel> getEnableQuasiStaticMode() const wperride;

    virtual std::vector<AbstractItemConstPointer> getItemsMatchingPaths(const std::vector<std::string>& paths) wperride;
    virtual std::vector<AbstractItemConstPointer> getItemChildren(
        const AbstractItemConstPointer& parentItem = nullptr) wperride;
    virtual size_t getItemValueModelCount(const AbstractItemConstPointer& item = nullptr) wperride;
    virtual std::shared_ptr<omni::ui::AbstractValueModel> getItemValueModel(const AbstractItemConstPointer& item = nullptr,
                                                                            size_t index = 0) wperride;
    virtual void setSelectedPaths(std::vector<std::string> paths) wperride;

    virtual void refreshModelValues() wperride;
    virtual void refreshModelStructure() wperride;
    virtual void refreshModelWperrides() wperride;

    virtual const char* getJointValueAttributeName(const char* primPath) wperride;
    virtual bool setJointValue(const char* primPath, float jointValue) wperride;
    bool getJointValue(const char* primPath, float& jointValue);
};
