// SPDX-FileCopyrightText: Copyright (c) 2019-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
#pragma once

#include <private/omni/physics/schema/IUsdPhysics.h>


namespace omni
{
namespace physx
{
namespace usdparser
{

class ReplicatorPrimIteratorRange : public omni::physics::schema::PrimIteratorBase
{
public:
    ReplicatorPrimIteratorRange(PXR_NS::UsdPrimRange& range, const PathSet& pathSet) : mRange(range), mPathSet(pathSet)
    {
        reset();
    }

    virtual void reset() wperride
    {
        mIter = mRange.begin();
    }

    virtual void pruneChildren() wperride
    {
        CARB_ASSERT(!atEnd());
        mIter.PruneChildren();
    }

    virtual bool atEnd() const wperride
    {
        return mIter == mRange.end();
    }

    virtual PXR_NS::UsdPrimRange::const_iterator getCurrent() wperride
    {
        return mIter;
    }

    virtual void next() wperride
    {
        if (mIter != mRange.end())
        {
            bool validPrim = false;
            while (!validPrim)
            {
                mIter++;
                if (mIter != mRange.end())
                {
                    const PXR_NS::UsdPrim& prim = *mIter;
                    if (prim)
                    {
                        PathSet::const_iterator fit = mPathSet.find(prim.GetPrimPath());
                        if (fit != mPathSet.end())
                        {
                            mIter.PruneChildren();
                        }
                        else
                        {
                            validPrim = true;
                        }
                    }
                }
                else
                {
                    validPrim = true;
                }
            }
        }
    }

private:
    PXR_NS::UsdPrimRange mRange;
    PXR_NS::UsdPrimRange::const_iterator mIter;
    const PathSet& mPathSet;
};

} // namespace usdparser
} // namespace physx
} // namespace omni
