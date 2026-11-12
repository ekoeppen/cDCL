cmake_minimum_required (VERSION 3.21)
project (dcl)

option(CDCL_BUILD_TOOLS "Build cDCL CLI tools" ${PROJECT_IS_TOP_LEVEL})
option(CDCL_BUILD_TESTS "Build cDCL tests" ${PROJECT_IS_TOP_LEVEL})
option(CDCL_INSTALL "Enable cDCL install rules" ${PROJECT_IS_TOP_LEVEL})

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 20)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)

    # build type -- https://blog.kitware.com/cmake-and-the-default-build-type/
    set(default_build_type "Release")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
        set(default_build_type "Debug")
    endif()

    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        message(STATUS "Setting build type to '${default_build_type}' as none was specified.")
        set(CMAKE_BUILD_TYPE "${default_build_type}" CACHE STRING "Choose the type of build." FORCE)
        set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release")
    endif()

    # Default to building shared libraries when built standalone
    option(BUILD_SHARED_LIBS "Build using shared libraries" ON)

    if(WIN32 AND MINGW)
        if(NOT BUILD_SHARED_LIBS)
            add_link_options(-static)
        endif()
        add_link_options(-static-libgcc -static-libstdc++)
    endif()

    set(CMAKE_MACOSX_RPATH 1)
    set(CMAKE_SKIP_BUILD_RPATH FALSE)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)
    set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
    list(FIND CMAKE_PLATFORM_IMPLICIT_LINK_DIRECTORIES "${CMAKE_INSTALL_PREFIX}/lib" isSystemDir)
    if("${isSystemDir}" STREQUAL "-1")
        set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")
    endif()
endif()

if(CDCL_BUILD_TESTS)
    include(CTest)
endif()

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_compile_options(
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>>:-Wno-multichar>
)

add_library (K
K/Defines/KDefinitions.cpp
K/Exceptions/TException.cpp
K/Exceptions/Errors/TError.cpp
K/Exceptions/Errors/TMemError.cpp
K/Exceptions/IO/TEOFException.cpp
K/Exceptions/IO/TIOException.cpp
K/Misc/CRC32.cpp
K/Misc/TCircleBuffer.cpp
K/Streams/TFileStream.cpp
K/Streams/TStream.cpp
K/Crypto/UDES.cpp
K/Crypto/UDESTables.cpp
K/Math/TInt64.cpp
K/Math/TSInt64.cpp
K/Math/TUInt64.cpp
K/Math/UTInt64.cpp
K/Misc/UBase64.cpp
K/Misc/TRefCounter.cpp
K/Unicode/TString.cpp
K/Unicode/TStringRef.cpp
K/Unicode/UUTF16Conv.cpp
K/Unicode/UUTF16CStr.cpp
K/Threads/TCondVar.cpp
K/Threads/TMutex.cpp
K/Threads/TThread.cpp
K/Log/KLog.cpp
K/Log/KLogSinks.cpp
)

add_library(cDCL::K ALIAS K)

target_include_directories(K PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

target_sources(K PRIVATE
    K/Misc/TMappedFile.cpp
)
target_link_libraries(K PRIVATE Threads::Threads)
target_compile_features(K PUBLIC cxx_std_20)
set_target_properties(K PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(K PRIVATE
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wno-multichar>
)
target_compile_options(K PUBLIC
    $<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>
)

add_library (DCL
DCL/Communication_Layers/TDCLBufferedPipe.cpp
DCL/Communication_Layers/TDCLCommLayer.cpp
DCL/Communication_Layers/TDCLMNPPipe.cpp
DCL/Communication_Layers/TDCLHammerPipe.cpp
DCL/Communication_Layers/TDCLPipe.cpp
DCL/Communication_Layers/TDCLPipeProxy.cpp
DCL/Communication_Layers/TDCLSyncCommLayer.cpp
DCL/Communication_Layers/Common/TDCLSocket.cpp
DCL/Communication_Layers/Common/TDCLWakeableWait.cpp
DCL/Data/Text/TDCLStyleRef.cpp
DCL/Data/Text/TDCLFontSpecification.cpp
DCL/Data/Text/TDCLClParagraph.cpp
DCL/Exceptions/Errors/TDCLBadParamError.cpp
DCL/Exceptions/Errors/TDCLBadStateError.cpp
DCL/Exceptions/Errors/TDCLLimitReachedError.cpp
DCL/Exceptions/Errors/TDCLMemError.cpp
DCL/Exceptions/Errors/TDCLNotImplementedError.cpp
DCL/Exceptions/Errors/TDCLUnknownError.cpp
DCL/Exceptions/IO_Exceptions/TDCLDoesntExistException.cpp
DCL/Exceptions/IO_Exceptions/TDCLEOFException.cpp
DCL/Exceptions/IO_Exceptions/TDCLExistsAlreadyException.cpp
DCL/Exceptions/IO_Exceptions/TDCLFullException.cpp
DCL/Exceptions/IO_Exceptions/TDCLIOException.cpp
DCL/Exceptions/IO_Exceptions/TDCLPermissionException.cpp
DCL/Exceptions/IO_Exceptions/TDCLPositionException.cpp
DCL/Exceptions/IO_Exceptions/TDCLReadOnlyException.cpp
DCL/Exceptions/IO_Exceptions/TDCLTimeoutException.cpp
DCL/Exceptions/Link_Exceptions/TDCLBadAppCmdException.cpp
DCL/Exceptions/Link_Exceptions/TDCLBadDockCmdException.cpp
DCL/Exceptions/Link_Exceptions/TDCLLinkException.cpp
DCL/Exceptions/Link_Exceptions/TDCLUnexpDockCmdException.cpp
DCL/Exceptions/TDCLClassCastException.cpp
DCL/Exceptions/TDCLException.cpp
DCL/Exceptions/TDCLNewtonException.cpp
DCL/Exceptions/TDCLNotAvailableException.cpp
DCL/Exceptions/TDCLNSException.cpp
DCL/Exceptions/TDCLPackageException.cpp
DCL/Exceptions/TDCLUserCancelledException.cpp
DCL/Exceptions/Thread_Exceptions/TDCLSemaphoreBusyException.cpp
DCL/Exceptions/Thread_Exceptions/TDCLThreadActiveException.cpp
DCL/Exceptions/Thread_Exceptions/TDCLThreadDeadLockException.cpp
DCL/Exceptions/Thread_Exceptions/TDCLThreadException.cpp
DCL/Exceptions/Thread_Exceptions/TDCLThreadStoppedException.cpp
DCL/Interfaces/Common/TDCLLogApplication.cpp
DCL/Interfaces/TDCLApplication.cpp
DCL/Interfaces/TDCLEvent.cpp
DCL/Interfaces/TDCLEventQueue.cpp
DCL/Interfaces/TDCLFile.cpp
DCL/Interfaces/TDCLFolder.cpp
DCL/Interfaces/TDCLFSItem.cpp
DCL/Interfaces/TDCLFSItemRef.cpp
DCL/Interfaces/TDCLRootFolder.cpp
DCL/Interfaces/UDCLTime.cpp
DCL/Link/App_Commands/TDCLAppCmdFile.cpp
DCL/Link/App_Commands/TDCLAppCmdKbdChar.cpp
DCL/Link/App_Commands/TDCLAppCmdString.cpp
DCL/Link/App_Commands/TDCLAppCommand.cpp
DCL/Link/Dock_Commands/TDCLDockCmdArray.cpp
DCL/Link/Dock_Commands/TDCLDockCmdCString.cpp
DCL/Link/Dock_Commands/TDCLDockCmdDesktopInfo.cpp
DCL/Link/Dock_Commands/TDCLDockCmdGeneric.cpp
DCL/Link/Dock_Commands/TDCLDockCmdLoadPkg.cpp
DCL/Link/Dock_Commands/TDCLDockCmdNewtonInfo.cpp
DCL/Link/Dock_Commands/TDCLDockCmdNewtonName.cpp
DCL/Link/Dock_Commands/TDCLDockCmdNoData.cpp
DCL/Link/Dock_Commands/TDCLDockCmdNSObject.cpp
DCL/Link/Dock_Commands/TDCLDockCmdPackageList.cpp
DCL/Link/Dock_Commands/TDCLDockCmdPassword.cpp
DCL/Link/Dock_Commands/TDCLDockCmdSingleLong.cpp
DCL/Link/Dock_Commands/TDCLDockCmdTwoNSObjects.cpp
DCL/Link/Dock_Commands/TDCLDockCommand.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCommand.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdDeletePkg.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdEnterBreak.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdException.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdExceptionRef.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdExitBreak.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdFuncObj.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdLoadPkg.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdResult.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdStackFrame.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdText.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdCode.cpp
DCL/Link/Inspector_Commands/TDCLInspectorCmdCodeBlock.cpp
DCL/Link/Link_Engines/TDCLBrowseEngine.cpp
DCL/Link/Link_Engines/TDCLFileImportEngine.cpp
DCL/Link/Link_Engines/TDCLKeyboardEngine.cpp
DCL/Link/Link_Engines/TDCLLinkEngine.cpp
DCL/Link/Link_Engines/TDCLLoadPkgEngine.cpp
DCL/Link/Link_Engines/TDCLSyncEngine.cpp
DCL/Link/TDCLDockLink.cpp
DCL/Link/TDCLFullDockLink.cpp
DCL/Link/TDCLLink.cpp
DCL/Link/TDCLLoadPackageLink.cpp
DCL/Link/TDCLInspectorLink.cpp
DCL/NS_Objects/Exchange/TDCLNSCodec.cpp
DCL/NS_Objects/Exchange/TDCLNSDecoder.cpp
DCL/NS_Objects/Exchange/TDCLNSEncoder.cpp
DCL/NS_Objects/Exchange/TDCLNSOFDecoder.cpp
DCL/NS_Objects/Exchange/TDCLNSOFEncoder.cpp
DCL/NS_Objects/Exchange/TDCLPkgDecoder.cpp
DCL/NS_Objects/Exchange/TDCLPkgEncoder.cpp
DCL/NS_Objects/Exchange/TDCLTextDecoder.cpp
DCL/NS_Objects/Exchange/TDCLTextEncoder.cpp
DCL/NS_Objects/Exchange/TDCLXMLDecoder.cpp
DCL/NS_Objects/Exchange/TDCLXMLEncoder.cpp
DCL/NS_Objects/Objects/KDCLSYM.cpp
DCL/NS_Objects/Objects/TDCLNSArray.cpp
DCL/NS_Objects/Objects/TDCLNSBinary.cpp
DCL/NS_Objects/Objects/TDCLNSFrame.cpp
DCL/NS_Objects/Objects/TDCLNSFunction.cpp
DCL/NS_Objects/Objects/TDCLNSObject.cpp
DCL/NS_Objects/Objects/TDCLNSRef.cpp
DCL/NS_Objects/Objects/TDCLNSString.cpp
DCL/NS_Objects/Objects/TDCLNSSymbol.cpp
DCL/NS_Objects/Objects/TDCLNSWeakRef.cpp
DCL/Package/TDCLPackage.cpp
DCL/Package/TDCLPkgNOSPart.cpp
DCL/Package/TDCLPkgPart.cpp
DCL/Package/TDCLPkgRelocatablePart.cpp
DCL/Package/UDCLPaperback.cpp
DCL/Server/TDCLOneLinkServer.cpp
DCL/Server/TDCLServer.cpp
DCL/Server/TDCLSimpleServer.cpp
DCL/Server/TDCLSingleLinkServer.cpp
DCL/Streams/TDCLMemStream.cpp
DCL/Streams/TDCLStdStream.cpp
DCL/Streams/TDCLStream.cpp
)

add_library(cDCL::DCL ALIAS DCL)

target_include_directories(DCL PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(DCL PUBLIC K)
set_target_properties(DCL PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(DCL PRIVATE
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wno-multichar>
)

if (WIN32)
    target_sources(DCL PRIVATE
        DCL/Communication_Layers/Win32/TDCLWakeableWaitWin32.cpp
        DCL/Communication_Layers/Win32/TDCLWin32Socket.cpp
        DCL/Interfaces/Win32/TDCLWin32File.cpp
        DCL/Interfaces/Win32/TDCLWin32Files.cpp
        DCL/Interfaces/Win32/TDCLWin32Dir.cpp
        DCL/Interfaces/Win32/TDCLWin32DirBase.cpp
        DCL/Interfaces/Win32/TDCLWin32RootDir.cpp
    )
    target_link_libraries(DCL PUBLIC ws2_32)
else()
    target_sources(DCL PRIVATE
        DCL/Communication_Layers/POSIX/TDCLBSDSocket.cpp
        DCL/Communication_Layers/POSIX/TDCLFDSerialPort.cpp
        DCL/Communication_Layers/POSIX/TDCLWakeableWaitPOSIX.cpp
        DCL/Interfaces/POSIX/TDCLPOSIXDir.cpp
        DCL/Interfaces/POSIX/TDCLPOSIXDirBase.cpp
        DCL/Interfaces/POSIX/TDCLPOSIXFile.cpp
        DCL/Interfaces/POSIX/TDCLPOSIXFiles.cpp
        DCL/Interfaces/POSIX/TDCLPOSIXRootDir.cpp
    )
    target_link_libraries(DCL PRIVATE Threads::Threads)
endif()

set(K_HEADERS
K/Crypto/U3DES.h
K/Crypto/UDES.h
K/Defines/KDefinitions.h
K/Defines/UByteSex.h
K/Exceptions/TException.h
K/Exceptions/Errors/TError.h
K/Exceptions/Errors/TMemError.h
K/Exceptions/IO/TEOFException.h
K/Exceptions/IO/TIOException.h
K/Log/KLog.h
K/Log/KLogSinks.h
K/Math/TInt64.h
K/Math/TSInt64.h
K/Math/TUInt64.h
K/Math/UTInt64.h
K/Misc/RelocHack.h
K/Misc/CRC32.h
K/Misc/TCircleBuffer.h
K/Misc/TDoubleLinkedList.h
K/Misc/TMappedFile.h
K/Misc/TNameServerSingleton.h
K/Misc/TRefCounter.h
K/Misc/TSmartPtr.h
K/Misc/UBase64.h
K/Streams/TFileStream.h
K/Streams/TMemoryStream.h
K/Streams/TRandomAccessStream.h
K/Streams/TResetStream.h
K/Streams/TStream.h
K/Tests/KDebug.h
K/Tests/TFunctionMonitor.h
K/Tests/TMonitorMethodClient.h
K/Tests/TNewtonTraceMonitor.h
K/Tests/TTraceMonitor.h
K/Threads/TCondVar.h
K/Threads/TMutex.h
K/Threads/TThread.h
K/Unicode/TMutableStringRef.h
K/Unicode/TString.h
K/Unicode/TStringRef.h
K/Unicode/UnicodeDefinitions.h
K/Unicode/UUTF16Conv.h
K/Unicode/UUTF16CStr.h
K/XML/UExpatUtils.h
)

set(DCL_HEADERS
DCL/Communication_Layers/Common/TDCLSocket.h
DCL/Communication_Layers/Common/TDCLWakeableWait.h
DCL/Communication_Layers/POSIX/TDCLBSDSocket.h
DCL/Communication_Layers/Win32/TDCLWin32Socket.h
DCL/Communication_Layers/POSIX/TDCLFDSerialPort.h
DCL/Communication_Layers/TDCLBufferedPipe.h
DCL/Communication_Layers/TDCLCommLayer.h
DCL/Communication_Layers/TDCLMNPPipe.h
DCL/Communication_Layers/TDCLHammerPipe.h
DCL/Communication_Layers/TDCLPipe.h
DCL/Communication_Layers/TDCLPipeProxy.h
DCL/Communication_Layers/TDCLSyncCommLayer.h
DCL/Data/Picture/TDCLPicture.h
DCL/Data/Text/TDCLClParagraph.h
DCL/Data/Text/TDCLFontSpecification.h
DCL/Data/Text/TDCLRichText.h
DCL/Data/Text/TDCLStyleRef.h
DCL/Exceptions/Errors/TDCLBadParamError.h
DCL/Exceptions/Errors/TDCLBadStateError.h
DCL/Exceptions/Errors/TDCLLimitReachedError.h
DCL/Exceptions/Errors/TDCLMemError.h
DCL/Exceptions/Errors/TDCLNotImplementedError.h
DCL/Exceptions/Errors/TDCLUnknownError.h
DCL/Exceptions/IO_Exceptions/TDCLDoesntExistException.h
DCL/Exceptions/IO_Exceptions/TDCLEOFException.h
DCL/Exceptions/IO_Exceptions/TDCLExistsAlreadyException.h
DCL/Exceptions/IO_Exceptions/TDCLFullException.h
DCL/Exceptions/IO_Exceptions/TDCLIOException.h
DCL/Exceptions/IO_Exceptions/TDCLPermissionException.h
DCL/Exceptions/IO_Exceptions/TDCLPositionException.h
DCL/Exceptions/IO_Exceptions/TDCLReadOnlyException.h
DCL/Exceptions/IO_Exceptions/TDCLTimeoutException.h
DCL/Exceptions/Link_Exceptions/TDCLBadAppCmdException.h
DCL/Exceptions/Link_Exceptions/TDCLBadDockCmdException.h
DCL/Exceptions/Link_Exceptions/TDCLLinkException.h
DCL/Exceptions/Link_Exceptions/TDCLUnexpDockCmdException.h
DCL/Exceptions/TDCLClassCastException.h
DCL/Exceptions/TDCLException.h
DCL/Exceptions/TDCLNewtonException.h
DCL/Exceptions/TDCLNotAvailableException.h
DCL/Exceptions/TDCLNSException.h
DCL/Exceptions/TDCLPackageException.h
DCL/Exceptions/TDCLUserCancelledException.h
DCL/Exceptions/Thread_Exceptions/TDCLSemaphoreBusyException.h
DCL/Exceptions/Thread_Exceptions/TDCLThreadActiveException.h
DCL/Exceptions/Thread_Exceptions/TDCLThreadDeadLockException.h
DCL/Exceptions/Thread_Exceptions/TDCLThreadException.h
DCL/Exceptions/Thread_Exceptions/TDCLThreadStoppedException.h
DCL/Headers/DCLDefinitions.h
DCL/Headers/DCLErrorMessages.h
DCL/Headers/DCLStrings.h
DCL/Interfaces/Common/TDCLLogApplication.h
DCL/Interfaces/IDCLFiles.h
DCL/Interfaces/POSIX/Compat/libgen.h
DCL/Interfaces/POSIX/TDCLPOSIXDir.h
DCL/Interfaces/POSIX/TDCLPOSIXDirBase.h
DCL/Interfaces/POSIX/TDCLPOSIXFile.h
DCL/Interfaces/POSIX/TDCLPOSIXFiles.h
DCL/Interfaces/POSIX/TDCLPOSIXRootDir.h
DCL/Interfaces/TDCLApplication.h
DCL/Interfaces/TDCLEvent.h
DCL/Interfaces/TDCLEventQueue.h
DCL/Interfaces/TDCLFile.h
DCL/Interfaces/TDCLFolder.h
DCL/Interfaces/TDCLFSItem.h
DCL/Interfaces/TDCLFSItemRef.h
DCL/Interfaces/TDCLRootFolder.h
DCL/Interfaces/TStoppable.h
DCL/Interfaces/UDCLTime.h
DCL/Link/App_Commands/TDCLAppCmdFile.h
DCL/Link/App_Commands/TDCLAppCmdKbdChar.h
DCL/Link/App_Commands/TDCLAppCmdString.h
DCL/Link/App_Commands/TDCLAppCommand.h
DCL/Link/Dock_Commands/TDCLDockCmdArray.h
DCL/Link/Dock_Commands/TDCLDockCmdBackupIDs.h
DCL/Link/Dock_Commands/TDCLDockCmdCString.h
DCL/Link/Dock_Commands/TDCLDockCmdDesktopInfo.h
DCL/Link/Dock_Commands/TDCLDockCmdGeneric.h
DCL/Link/Dock_Commands/TDCLDockCmdLoadPkg.h
DCL/Link/Dock_Commands/TDCLDockCmdNewtonInfo.h
DCL/Link/Dock_Commands/TDCLDockCmdNewtonName.h
DCL/Link/Dock_Commands/TDCLDockCmdNoData.h
DCL/Link/Dock_Commands/TDCLDockCmdNSObject.h
DCL/Link/Dock_Commands/TDCLDockCmdPackageList.h
DCL/Link/Dock_Commands/TDCLDockCmdPassword.h
DCL/Link/Dock_Commands/TDCLDockCmdSingleLong.h
DCL/Link/Dock_Commands/TDCLDockCmdTwoNSObjects.h
DCL/Link/Dock_Commands/TDCLDockCommand.h
DCL/Link/Inspector_Commands/TDCLInspectorCommand.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdDeletePkg.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdEnterBreak.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdException.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdExceptionRef.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdExitBreak.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdFuncObj.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdLoadPkg.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdResult.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdStackFrame.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdText.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdCode.h
DCL/Link/Inspector_Commands/TDCLInspectorCmdCodeBlock.h
DCL/Link/Link_Engines/TDCLBrowseEngine.h
DCL/Link/Link_Engines/TDCLFileImportEngine.h
DCL/Link/Link_Engines/TDCLKeyboardEngine.h
DCL/Link/Link_Engines/TDCLLinkEngine.h
DCL/Link/Link_Engines/TDCLLoadPkgEngine.h
DCL/Link/Link_Engines/TDCLSyncEngine.h
DCL/Link/Link_Engines/TDCLSyncSourceEngine.h
DCL/Link/TDCLDockLink.h
DCL/Link/TDCLFullDockLink.h
DCL/Link/TDCLLink.h
DCL/Link/TDCLLoadPackageLink.h
DCL/Link/TDCLInspectorLink.h
DCL/Log/DCLLog.h
DCL/NS_Objects/Exchange/KDCLNSOF.h
DCL/NS_Objects/Exchange/KDCLPkg.h
DCL/NS_Objects/Exchange/TDCLNSCodec.h
DCL/NS_Objects/Exchange/TDCLNSDecoder.h
DCL/NS_Objects/Exchange/TDCLNSEncoder.h
DCL/NS_Objects/Exchange/TDCLNSOFDecoder.h
DCL/NS_Objects/Exchange/TDCLNSOFEncoder.h
DCL/NS_Objects/Exchange/TDCLPkgDecoder.h
DCL/NS_Objects/Exchange/TDCLPkgEncoder.h
DCL/NS_Objects/Exchange/TDCLTextDecoder.h
DCL/NS_Objects/Exchange/TDCLTextEncoder.h
DCL/NS_Objects/Exchange/TDCLXMLDecoder.h
DCL/NS_Objects/Exchange/TDCLXMLEncoder.h
DCL/NS_Objects/KDCLNSErrors.h
DCL/NS_Objects/Objects/IStreamable.h
DCL/NS_Objects/Objects/KDCLSYM.h
DCL/NS_Objects/Objects/TDCLNSArray.h
DCL/NS_Objects/Objects/TDCLNSBinary.h
DCL/NS_Objects/Objects/TDCLNSFrame.h
DCL/NS_Objects/Objects/TDCLNSFunction.h
DCL/NS_Objects/Objects/TDCLNSObject.h
DCL/NS_Objects/Objects/TDCLNSRef.h
DCL/NS_Objects/Objects/TDCLNSString.h
DCL/NS_Objects/Objects/TDCLNSSymbol.h
DCL/NS_Objects/Objects/TDCLNSWeakRef.h
DCL/Package/KDCLPackageErrors.h
DCL/Package/TDCLPackage.h
DCL/Package/TDCLPkgNOSPart.h
DCL/Package/TDCLPkgPart.h
DCL/Package/TDCLPkgRelocatablePart.h
DCL/Package/UDCLPaperback.h
DCL/Server/TDCLOneLinkServer.h
DCL/Server/TDCLServer.h
DCL/Server/TDCLSimpleServer.h
DCL/Server/TDCLSingleLinkServer.h
DCL/Streams/TDCLMemStream.h
DCL/Streams/TDCLRandomAccessStream.h
DCL/Streams/TDCLStdStream.h
DCL/Streams/TDCLStream.h
)


if(CDCL_BUILD_TOOLS)
    add_subdirectory (Tools/ToolchainUtils)
    add_subdirectory (Tools/PackageUtils)
    add_subdirectory (Tools/NSOFtoXML)
    add_subdirectory (Tools/PackageLoader)
    add_subdirectory (Tools/SoupDownloader)
    add_subdirectory (Tools/FullDock)
    add_subdirectory (Tools/Inspector)
endif()

if(CDCL_BUILD_TESTS AND BUILD_TESTING)
    add_subdirectory (Tests)
endif()

if(CDCL_INSTALL)
    foreach(HEADER ${K_HEADERS} ${DCL_HEADERS})
        string(REGEX MATCH "(.*)[/\\]" DIR ${HEADER})
        install(FILES ${HEADER} DESTINATION include/${DIR} COMPONENT dev)
    endforeach()

    install(TARGETS K DCL
        RUNTIME DESTINATION bin COMPONENT dev
        LIBRARY DESTINATION lib COMPONENT dev
        ARCHIVE DESTINATION lib COMPONENT dev)
endif()
