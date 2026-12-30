#include "GMA3150FramebufferPrototype.h"
#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <libkern/OSByteOrder.h>

#define super IOFramebuffer
OSDefineMetaClassAndStructors(GMA3150FramebufferPrototype, IOFramebuffer);

static void logScanoutState(IOPCIDevice* device)
{
    UInt16 command = device->configRead16(kIOPCIConfigCommand);
    if (command == 0xffff || !(command & kIOPCICommandMemorySpace))
    {
        IOLog("GMA3150FramebufferPrototype: scanout unavailable; PCI memory decoding disabled or device inaccessible\n");
        return;
    }

    UInt8 pmOffset = 0;
    if (!device->findPCICapability(kIOPCIPowerManagementCapability, &pmOffset) ||
        pmOffset < 0x40 || pmOffset > 0xf8 || (pmOffset & 3))
    {
        IOLog("GMA3150FramebufferPrototype: scanout unavailable; PCI power state unknown\n");
        return;
    }
    UInt16 pmControl = device->configRead16(pmOffset + 4);
    if (pmControl == 0xffff || (pmControl & kPCIPMCSPowerStateMask) != kPCIPMCSPowerStateD0)
    {
        IOLog("GMA3150FramebufferPrototype: scanout unavailable; PCI device is not in D0\n");
        return;
    }

    IODeviceMemory* registers = device->getDeviceMemoryWithRegister(kIOPCIConfigBaseAddress0);
    if (!registers)
    {
        IOLog("GMA3150FramebufferPrototype: scanout unavailable; MMIO BAR missing\n");
        return;
    }

    // Pineview gen3 BAR0 offsets follow Linux i915 v4.19 i915_reg.h; addresses are not CPU pointers.
    static const struct Register {
        const char* name;
        UInt32 offset;
    } fields[] = {
        { "HTOTAL_A", 0x60000 }, { "HBLANK_A", 0x60004 },
        { "HSYNC_A", 0x60008 }, { "VTOTAL_A", 0x6000c },
        { "VBLANK_A", 0x60010 }, { "VSYNC_A", 0x60014 },
        { "PIPESRC_A", 0x6001c },
        { "HTOTAL_B", 0x61000 }, { "HBLANK_B", 0x61004 },
        { "HSYNC_B", 0x61008 }, { "VTOTAL_B", 0x6100c },
        { "VBLANK_B", 0x61010 }, { "VSYNC_B", 0x61014 },
        { "PIPESRC_B", 0x6101c }, { "LVDS", 0x61180 },
        { "PIPECONF_A", 0x70008 }, { "PIPECONF_B", 0x71008 },
        { "DSPACNTR", 0x70180 }, { "DSPAADDR", 0x70184 },
        { "DSPASTRIDE", 0x70188 }, { "DSPAPOS", 0x7018c },
        { "DSPASIZE", 0x70190 }, { "DSPBCNTR", 0x71180 },
        { "DSPBADDR", 0x71184 }, { "DSPBSTRIDE", 0x71188 },
        { "DSPBPOS", 0x7118c }, { "DSPBSIZE", 0x71190 }
    };
    const unsigned int count = sizeof(fields) / sizeof(fields[0]);
    for (unsigned int i = 0; i < count; ++i)
    {
        if (fields[i].offset > registers->getLength() ||
            registers->getLength() - fields[i].offset < sizeof(UInt32))
        {
            IOLog("GMA3150FramebufferPrototype: scanout unavailable; MMIO BAR too short for %s\n", fields[i].name);
            return;
        }
    }

    IOMemoryMap* map = device->mapDeviceMemoryWithRegister(
        kIOPCIConfigBaseAddress0, kIOMapReadOnly | kIOMapInhibitCache);
    if (!map)
    {
        IOLog("GMA3150FramebufferPrototype: scanout unavailable; MMIO mapping failed\n");
        return;
    }
    if (!map->getVirtualAddress() || map->getLength() < registers->getLength())
    {
        IOLog("GMA3150FramebufferPrototype: scanout unavailable; incomplete MMIO mapping\n");
        map->release();
        return;
    }

    // Matching samples do not prove a coherent snapshot or ownership of scanout memory.
    UInt32 first[sizeof(fields) / sizeof(fields[0])];
    UInt32 second[sizeof(fields) / sizeof(fields[0])];
    const volatile void* base = reinterpret_cast<const volatile void*>(map->getVirtualAddress());
    for (unsigned int i = 0; i < count; ++i)
        first[i] = OSReadLittleInt32(base, fields[i].offset);
    for (unsigned int i = 0; i < count; ++i)
        second[i] = OSReadLittleInt32(base, fields[i].offset);
    map->release();

    bool changed = false;
    for (unsigned int i = 0; i < count; ++i)
        changed |= first[i] != second[i];
    IOLog("GMA3150FramebufferPrototype: scanout sample %s; not synchronized with display owner\n",
          changed ? "changed between reads" : "matched on two reads");
    for (unsigned int i = 0; i < count; ++i)
        IOLog("GMA3150FramebufferPrototype: %s [0x%05lx] = 0x%08lx / 0x%08lx\n",
              fields[i].name, (unsigned long)fields[i].offset,
              (unsigned long)first[i], (unsigned long)second[i]);
}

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

    logScanoutState(device);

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
