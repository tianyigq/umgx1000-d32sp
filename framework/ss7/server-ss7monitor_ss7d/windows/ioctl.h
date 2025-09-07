// ioctl.h    Include file for watchdog Driver
//
// Define the IOCTL codes we will use.  The IOCTL code contains a command
// identifier, plus other information about the device, the type of access
// with which the file must have been opened, and the type of buffering.
//

// Device type           -- in the "User Defined" range."
#define WATCHDOG_TYPE 45000

// The IOCTL function codes from 0x800 to 0xFFF are for customer use.

#define IOCTL_STARTWATCHDOG \
    CTL_CODE( WATCHDOG_TYPE, 0x900, METHOD_BUFFERED, FILE_ALL_ACCESS )

#define IOCTL_RESETWATCHDOG \
    CTL_CODE( WATCHDOG_TYPE, 0x901, METHOD_BUFFERED, FILE_ALL_ACCESS )

#define IOCTL_DISABLEWATCHDOG \
    CTL_CODE( WATCHDOG_TYPE, 0x902, METHOD_BUFFERED, FILE_ALL_ACCESS )

typedef struct  _PORT_WRITE_INPUT
{
    ULONG   PortAddress;     // Port # to write to
    UCHAR   CharData;
}PORT_WRITE_INPUT, *PPORT_WRITE_INPUT;
