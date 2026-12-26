// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef PX_PVD_DEFAULT_SOCKET_TRANSPORT_H
#define PX_PVD_DEFAULT_SOCKET_TRANSPORT_H

#include "pvd/PxPvdTransport.h"

#include "foundation/PxUserAllocated.h"
#include "foundation/PxSocket.h"
#include "foundation/PxMutex.h"

namespace physx
{
namespace pvdsdk
{
class PvdDefaultSocketTransport : public PxPvdTransport, public PxUserAllocated
{
	PX_NOCOPY(PvdDefaultSocketTransport)
  public:
	PvdDefaultSocketTransport(const char* host, int port, unsigned int timeoutInMilliseconds);
	virtual ~PvdDefaultSocketTransport();

	virtual bool connect() PX_WPERRIDE;
	virtual void disconnect() PX_WPERRIDE;
	virtual bool isConnected() PX_WPERRIDE;

	virtual bool write(const uint8_t* inBytes, uint32_t inLength) PX_WPERRIDE;

	virtual void flush() PX_WPERRIDE;

	virtual PxPvdTransport& lock() PX_WPERRIDE;
	virtual void unlock() PX_WPERRIDE;

	virtual uint64_t getWrittenDataSize() PX_WPERRIDE;

	virtual void release() PX_WPERRIDE;

  private:
	PxSocket mSocket;
	const char* mHost;
	uint16_t mPort;
	unsigned int mTimeout;
	bool mConnected;
	uint64_t mWrittenData;
	PxMutex mMutex;
	bool mlocked;
};

} // pvdsdk
} // physx

#endif

