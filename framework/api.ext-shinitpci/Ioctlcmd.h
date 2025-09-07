#ifndef IOCTLCMD_H
#define IOCTLCMD_H


#ifdef OS_MSWIN

#define IOCTL_DEVICE_KRNLDRVR 45000


#define IOCTL_HwGetSerialNum  \
    CTL_CODE(IOCTL_DEVICE_KRNLDRVR,  0x844, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_HwGetBoardModel \
    CTL_CODE(IOCTL_DEVICE_KRNLDRVR,  0x868, METHOD_NEITHER, FILE_ANY_ACCESS) //add by wangjiang 2002.10.23


#endif /* MSWIN */

#ifdef OS_LINUX
#define SHD_IOC_MAGIC 'w'
#define IOCTL_HwGetSerialNum      _IOWR(SHD_IOC_MAGIC, 0x04, unsigned long)
#define IOCTL_HwGetBoardModel   _IOWR(SHD_IOC_MAGIC, 0x08, unsigned long)
#endif /* LINUX */

#if  defined(OS_SUN)
#define IOCTL_SHD_MAGIC ('s'<<24|'h'<<16|'d'<<8)
#define IOCTL_HwGetSerialNum      (IOCTL_SHD_MAGIC| 0x04)
#define IOCTL_HwGetBoardModel   (IOCTL_SHD_MAGIC| 0x08)
#endif

#endif

