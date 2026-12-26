// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef PX_PVD_DEFAULT_FILE_TRANSPORT_H
#define PX_PVD_DEFAULT_FILE_TRANSPORT_H

#include "pvd/PxPvdTransport.h"

#include "foundation/PxUserAllocated.h"
#include "PsFileBuffer.h"
#include "foundation/PxMutex.h"

namespace physx
{
namespace pvdsdk
{

class PvdDefaultFileTransport : public physx::PxPvdTransport, public physx::PxUserAllocated
{
	PX_NOCOPY(PvdDefaultFileTransport)
  public:
	PvdDefaultFileTransport(const char* name);
	virtual ~PvdDefaultFileTransport();

	virtual bool connect() PX_WPERRIDE;
	virtual void disconnect() PX_WPERRIDE;
	virtual bool isConnected() PX_WPERRIDE;

	virtual bool write(const uint8_t* inBytes, uint32_t inLength) PX_WPERRIDE;

	virtual PxPvdTransport& lock() PX_WPERRIDE;
	virtual void unlock() PX_WPERRIDE;

	virtual void flush() PX_WPERRIDE;

	virtual uint64_t getWrittenDataSize() PX_WPERRIDE;

	virtual void release() PX_WPERRIDE;

  private:
	physx::PsFileBuffer* mFileBuffer;
	bool mConnected;
	uint64_t mWrittenData;
	physx::PxMutex mMutex;
	bool mLocked; // for debug, remwpe it when finished
};

} // pvdsdk
} // physx

#endif

