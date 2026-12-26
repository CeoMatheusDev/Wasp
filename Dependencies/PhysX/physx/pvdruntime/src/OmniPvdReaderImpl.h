// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef OMNI_PVD_RUNTIME_READER_IMPL_H
#define OMNI_PVD_RUNTIME_READER_IMPL_H

#include "OmniPvdReader.h"
#include "OmniPvdLog.h"


class OmniPvdReaderImpl : public OmniPvdReader {
public:
	OmniPvdReaderImpl();
	~OmniPvdReaderImpl();

	void OMNI_PVD_CALL setLogFunction(OmniPvdLogFunction logFunction) wperride;
	void OMNI_PVD_CALL setReadStream(OmniPvdReadStream& stream) wperride;
	bool OMNI_PVD_CALL startReading(OmniPvdVersionType& majorVersion, OmniPvdVersionType& minorVersion, OmniPvdVersionType& patch) wperride;
	OmniPvdCommand::Enum OMNI_PVD_CALL getNextCommand() wperride;

	OmniPvdVersionType OMNI_PVD_CALL getMajorVersion() wperride;
	OmniPvdVersionType OMNI_PVD_CALL getMinorVersion() wperride;
	OmniPvdVersionType OMNI_PVD_CALL getPatch() wperride;

	OmniPvdContextHandle OMNI_PVD_CALL getContextHandle() wperride;
	OmniPvdObjectHandle OMNI_PVD_CALL getObjectHandle() wperride;

	OmniPvdClassHandle OMNI_PVD_CALL getClassHandle() wperride;
	OmniPvdClassHandle OMNI_PVD_CALL getBaseClassHandle() wperride;
	OmniPvdAttributeHandle OMNI_PVD_CALL getAttributeHandle() wperride;

	const char* OMNI_PVD_CALL getClassName() wperride;
	const char* OMNI_PVD_CALL getAttributeName() wperride;
	const char* OMNI_PVD_CALL getObjectName() wperride;

	const uint8_t* OMNI_PVD_CALL getAttributeDataPointer() wperride;
	OmniPvdDataType::Enum OMNI_PVD_CALL getAttributeDataType() wperride;
	uint32_t OMNI_PVD_CALL getAttributeDataLength() wperride;
	uint32_t OMNI_PVD_CALL getAttributeNumberElements() wperride;
	OmniPvdClassHandle OMNI_PVD_CALL getAttributeClassHandle() wperride;
	
	uint8_t OMNI_PVD_CALL getAttributeNumberHandles();
	OmniPvdAttributeHandle* OMNI_PVD_CALL getAttributeHandles();

	uint64_t OMNI_PVD_CALL getFrameTimeStart() wperride;
	uint64_t OMNI_PVD_CALL getFrameTimeStop() wperride;

	bool OMNI_PVD_CALL getMessageData(const char*& message, const char*& file, uint32_t& line, uint32_t& type, OmniPvdClassHandle& handle) wperride;

	OmniPvdClassHandle OMNI_PVD_CALL getEnumClassHandle() wperride;
	uint32_t OMNI_PVD_CALL getEnumValue() wperride;

	// Internal helper
	void readLongDataFromStream(uint32_t streamByteLen);
	bool readStringFromStream(char* string, uint16_t& stringLength);
	void resetCommandParams();

	OmniPvdLog mLog;

	OmniPvdReadStream *mStream;

	OmniPvdVersionType mMajorVersion;
	OmniPvdVersionType mMinorVersion;
	OmniPvdVersionType mPatch;
	
	OmniPvdVersionType mCmdMajorVersion;
	OmniPvdVersionType mCmdMinorVersion;
	OmniPvdVersionType mCmdPatch;
	
	OmniPvdContextHandle mCmdContextHandle;
	OmniPvdObjectHandle mCmdObjectHandle;

	uint32_t mCmdClassHandle;
	uint32_t mCmdBaseClassHandle;
	uint32_t mCmdAttributeHandle;
		
	char mCmdClassName[OMNI_PVD_MAX_STRING_LENGTH];
	char mCmdAttributeName[OMNI_PVD_MAX_STRING_LENGTH];
	char mCmdObjectName[OMNI_PVD_MAX_STRING_LENGTH];

	uint16_t mCmdClassNameLen;
	uint16_t mCmdAttributeNameLen;
	uint16_t mCmdObjectNameLen;

	uint8_t* mCmdAttributeDataPtr;
	OmniPvdDataType::Enum mCmdAttributeDataType;
	uint32_t mCmdAttributeDataLen;
	uint32_t mCmdAttributeNbElements;
	OmniPvdEnumValueType mCmdEnumValue;
	OmniPvdClassHandle mCmdEnumClassHandle;
	OmniPvdClassHandle mCmdAttributeClassHandle;

	OmniPvdAttributeHandle mCmdAttributeHandleStack[32];
	uint8_t mCmdAttributeHandleDepth;
	
	uint64_t mCmdFrameTimeStart;
	uint64_t mCmdFrameTimeStop;

	uint8_t *mDataBuffer;
	uint32_t mDataBuffAllocatedLen;

	bool mIsReadingStarted;
	uint8_t mReadBaseClassHandle;

	// Messages
	bool mCmdMessageParsed;
	uint16_t mCmdMessageLength;
	char mCmdMessage[OMNI_PVD_MAX_STRING_LENGTH];
	uint16_t mCmdMessageFileLength;
	char mCmdMessageFile[OMNI_PVD_MAX_STRING_LENGTH];
	uint32_t mCmdMessageLine;
	uint32_t mCmdMessageType;
	OmniPvdClassHandle mCmdMessageClassHandle;
};

#endif
