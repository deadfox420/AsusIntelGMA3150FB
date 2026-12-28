#ifndef GMA3150FRAMEBUFFERPROTOTYPE_H
#define GMA3150FRAMEBUFFERPROTOTYPE_H

#include <IOKit/graphics/IOFramebuffer.h>
#include <IOKit/pci/IOPCIDevice.h>

class GMA3150FramebufferPrototype : public IOFramebuffer
{
    OSDeclareDefaultStructors(GMA3150FramebufferPrototype);

public:
    virtual IOService* probe(IOService* provider, SInt32* score);
    virtual IOReturn enableController();
    virtual IODeviceMemory* getApertureRange(IOPixelAperture aperture);
    virtual const char* getPixelFormats();
    virtual IOItemCount getDisplayModeCount();
    virtual IOReturn getDisplayModes(IODisplayModeID* modes);
    virtual IOReturn getInformationForDisplayMode(IODisplayModeID mode,
                                                   IODisplayModeInformation* info);
    virtual UInt64 getPixelFormatsForDisplayMode(IODisplayModeID mode, IOIndex depth);
    virtual IOReturn getPixelInformation(IODisplayModeID mode, IOIndex depth,
                                         IOPixelAperture aperture, IOPixelInformation* info);
    virtual IOReturn getCurrentDisplayMode(IODisplayModeID* mode, IOIndex* depth);
};

#endif
