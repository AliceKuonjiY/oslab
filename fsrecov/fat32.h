#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

// Copied from the manual

struct fat32hdr {
    u8  BS_jmpBoot[3];      // 跳转指令，启动代码入口
    u8  BS_OEMName[8];      // OEM 名称
    u16 BPB_BytsPerSec;     // 每扇区字节数
    u8  BPB_SecPerClus;     // 每簇扇区数
    u16 BPB_RsvdSecCnt;     // 保留扇区数（通常为32）
    u8  BPB_NumFATs;        // FAT 表数量（通常为2）
    u16 BPB_RootEntCnt;     // 根目录最大条目数（FAT32 通常为0）
    u16 BPB_TotSec16;       // 总扇区数（小于65536时使用）
    u8  BPB_Media;          // 介质描述符
    u16 BPB_FATSz16;        // 每个 FAT 表的扇区数（FAT32 通常为0）
    u16 BPB_SecPerTrk;      // 每磁道扇区数
    u16 BPB_NumHeads;       // 磁头数
    u32 BPB_HiddSec;        // 隐藏扇区数
    u32 BPB_TotSec32;       // 总扇区数（大于65535时使用）
    u32 BPB_FATSz32;        // 每个 FAT 表的扇区数（FAT32 专用）
    u16 BPB_ExtFlags;       // 扩展标志
    u16 BPB_FSVer;          // 文件系统版本号
    u32 BPB_RootClus;       // 根目录起始簇号
    u16 BPB_FSInfo;         // FSInfo 结构扇区号
    u16 BPB_BkBootSec;      // 备份引导扇区号
    u8  BPB_Reserved[12];   // 保留字段
    u8  BS_DrvNum;          // 物理驱动器号
    u8  BS_Reserved1;       // 保留
    u8  BS_BootSig;         // 扩展引导标志
    u32 BS_VolID;           // 卷序列号
    u8  BS_VolLab[11];      // 卷标
    u8  BS_FilSysType[8];   // 文件系统类型字符串（如 "FAT32   "）
    u8  __padding_1[420];   // 填充，使结构体大小与扇区对齐
    u16 Signature_word;     // 引导扇区签名（0xAA55）
} __attribute__((packed));

struct fat32dent {
    u8  DIR_Name[11];       // 文件名（8.3 格式）
    u8  DIR_Attr;           // 文件属性
    u8  DIR_NTRes;          // 保留字段
    u8  DIR_CrtTimeTenth;   // 创建时间毫秒部分
    u16 DIR_CrtTime;        // 创建时间
    u16 DIR_CrtDate;        // 创建日期
    u16 DIR_LastAccDate;    // 最后访问日期
    u16 DIR_FstClusHI;      // 高位簇号
    u16 DIR_WrtTime;        // 最后写入时间
    u16 DIR_WrtDate;        // 最后写入日期
    u16 DIR_FstClusLO;      // 低位簇号
    u32 DIR_FileSize;       // 文件大小（字节数）
} __attribute__((packed));

struct fat32ldent {
    u8  LDIR_Ord;           // 顺序号（低位字节）
    u16 LDIR_Name1[5];      // 长文件名的前5个字符
    u8  LDIR_Attr;          // 文件属性（通常为0x0F，表示长文件名）
    u8  LDIR_Type;          // 长文件名类型（通常为0）
    u8  LDIR_Chksum;        // 校验和
    u16 LDIR_Name2[6];      // 长文件名的中间6个字符
    u16 LDIR_FstClusLO;     // 低位簇号（通常为0）
    u16 LDIR_Name3[2];      // 长文件名的最后2个字符
} __attribute__((packed));

struct bmphdr_t {
    u8 Reserved1[10];
    u32 offset;
    u8 Reserved2[4];
    u32 Width;
    u32 Height;
} __attribute__((packed));

#define min(x, y) (x < y ? x : y)
#define max(x, y) (x > y ? x : y)
#define abs(x) (x < 0 ? -x : x)

#define CLUS_INVALID   0xffffff7 // 无效簇号

#define ATTR_READ_ONLY 0x01 // 只读属性
#define ATTR_HIDDEN    0x02 // 隐藏属性
#define ATTR_SYSTEM    0x04 // 系统属性
#define ATTR_VOLUME_ID 0x08 // 卷标属性
#define ATTR_DIRECTORY 0x10 // 目录属性
#define ATTR_ARCHIVE   0x20 // 存档属性
