#include "GMA3150FramebufferPrototype.h"
#include <IOKit/IOLib.h>
#include <IOKit/IOPlatformExpert.h>
#include <pexpert/pexpert.h>
#include <libkern/OSByteOrder.h>
#include <libkern/c++/OSData.h>

#define super IOFramebuffer
OSDefineMetaClassAndStructors(GMA3150FramebufferPrototype, IOFramebuffer);

IOService* GMA3150FramebufferPrototype::probe(IOService* provider, SInt32* score)
{
    IOPCIDevice* device = OSDynamicCast(IOPCIDevice, provider);
    if (!device || !score)
        return 0;

    OSData* vendor = OSDynamicCast(OSData, device->getProperty("vendor-id"));
    OSData* deviceID = OSDynamicCast(OSData, device->getProperty("device-id"));
    if (!vendor || vendor->getLength() < sizeof(UInt32) ||
        !deviceID || deviceID->getLength() < sizeof(UInt32))
    {
        IOLog("GMA3150FramebufferPrototype: PCI identity unavailable in registry; declining match\n");
        return 0;
    }

    UInt32 vendorID = OSReadLittleInt32(vendor->getBytesNoCopy(), 0);
    UInt32 productID = OSReadLittleInt32(deviceID->getBytesNoCopy(), 0);
    if (vendorID != 0x8086 || productID != 0xa011)
        return 0;

    IOLog("GMA3150FramebufferPrototype: registry PCI %04lx:%04lx, score %ld\n",
          (unsigned long)vendorID, (unsigned long)productID, (long)*score);
    OSData* assigned = OSDynamicCast(OSData, device->getProperty("assigned-addresses"));
    if (assigned)
        IOLog("GMA3150FramebufferPrototype: registry assigned-addresses: %u bytes\n",
              (unsigned int)assigned->getLength());
    else
        IOLog("GMA3150FramebufferPrototype: registry assigned-addresses unavailable\n");

    IOPlatformExpert* platform = IOService::getPlatform();
    if (!platform)
        IOLog("GMA3150FramebufferPrototype: platform console information unavailable\n");
    else
    {
        PE_Video video = { 0 };
        IOReturn result = platform->getConsoleInfo(&video);
        if (result != kIOReturnSuccess)
            IOLog("GMA3150FramebufferPrototype: getConsoleInfo failed: 0x%08lx\n",
                  (unsigned long)(UInt32)result);
        else
        {
            IOLog("GMA3150FramebufferPrototype: global console snapshot (best-effort; may be stale)\n");
            IOLog("GMA3150FramebufferPrototype: width=%lu height=%lu rowBytes=%lu depth=%lu display=%lu\n",
                  video.v_width, video.v_height, video.v_rowBytes, video.v_depth, video.v_display);
            IOLog("GMA3150FramebufferPrototype: offset=%lu length=%lu rotate=%u scale=%u\n",
                  video.v_offset, video.v_length,
                  (unsigned int)video.v_rotate, (unsigned int)video.v_scale);
            if (!video.v_width || !video.v_height || !video.v_rowBytes || !video.v_depth)
                IOLog("GMA3150FramebufferPrototype: console geometry is incomplete or unavailable\n");
        }
    }

    // Probe has no power or display-owner contract for safe live MMIO reads.
    IOLog("GMA3150FramebufferPrototype: live scanout inspection unavailable; declining match\n");
    return 0;
}

IOReturn GMA3150FramebufferPrototype::enableController()
{
    return kIOReturnUnsupported;
}

IODeviceMemory* GMA3150FramebufferPrototype::getApertureRange(IOPixelAperture)
{
    return 0;
}

const char* GMA3150FramebufferPrototype::getPixelFormats()
{
    return "";
}

IOItemCount GMA3150FramebufferPrototype::getDisplayModeCount()
{
    return 0;
}

IOReturn GMA3150FramebufferPrototype::getDisplayModes(IODisplayModeID*)
{
    return kIOReturnUnsupported;
}

IOReturn GMA3150FramebufferPrototype::getInformationForDisplayMode(
    IODisplayModeID, IODisplayModeInformation*)
{
    return kIOReturnUnsupported;
}

UInt64 GMA3150FramebufferPrototype::getPixelFormatsForDisplayMode(IODisplayModeID, IOIndex)
{
    return 0;
}

IOReturn GMA3150FramebufferPrototype::getPixelInformation(
    IODisplayModeID, IOIndex, IOPixelAperture, IOPixelInformation*)
{
    return kIOReturnUnsupported;
}

IOReturn GMA3150FramebufferPrototype::getCurrentDisplayMode(IODisplayModeID*, IOIndex*)
{
    return kIOReturnUnsupported;
}
