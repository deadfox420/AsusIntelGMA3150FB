#include "GMA3150FramebufferPrototype.h"
#include <IOKit/IOLib.h>

#define super IOFramebuffer
OSDefineMetaClassAndStructors(GMA3150FramebufferPrototype, IOFramebuffer);

IOService* GMA3150FramebufferPrototype::probe(IOService* provider, SInt32* score)
{
    IOPCIDevice* device = OSDynamicCast(IOPCIDevice, provider);
    if (!device || !score)
        return 0;

    UInt16 vendor = device->configRead16(kIOPCIConfigVendorID);
    UInt16 deviceID = device->configRead16(kIOPCIConfigDeviceID);
    if (vendor != 0x8086 || deviceID != 0xa011)
        return 0;

    IOLog("GMA3150FramebufferPrototype: PCI %04x:%04x, score %ld\n",
          vendor, deviceID, (long)*score);
    const UInt8 bars[] = { kIOPCIConfigBaseAddress0, kIOPCIConfigBaseAddress2,
                           kIOPCIConfigBaseAddress3 };
    for (unsigned int i = 0; i < sizeof(bars) / sizeof(bars[0]); ++i)
    {
        IODeviceMemory* memory = device->getDeviceMemoryWithRegister(bars[i]);
        if (memory)
            IOLog("GMA3150FramebufferPrototype: BAR 0x%02x: %llu bytes at 0x%llx\n",
                  (unsigned int)bars[i], (unsigned long long)memory->getLength(),
                  (unsigned long long)memory->getPhysicalAddress());
        else
            IOLog("GMA3150FramebufferPrototype: BAR 0x%02x: no memory descriptor\n",
                  (unsigned int)bars[i]);
    }

    // Decline attachment until a real framebuffer implementation is ready.
    IOLog("GMA3150FramebufferPrototype: diagnostic probe only; declining match\n");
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
