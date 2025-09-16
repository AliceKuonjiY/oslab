#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <stdbool.h>
#include <time.h>
#include "fat32.h"

enum {
    CLUS_DENT,
    CLUS_BMPHDR,
    CLUS_BMPDATA,
    CLUS_NULL
};

bool is_continuity(struct fat32hdr *hdr, u32 now_clus, u32 width, int nxt_pad);
void get_filename(struct fat32dent *dent, char *buf);
int cluster_type(struct fat32hdr *hdr, u32 clus);
void *cluster_to_sec(struct fat32hdr *hdr, int n);
void *map_disk(const char *fname);

u32 data_start_sec;
u32 total_clusters;
u32 byte_pre_clus;

int main(int argc, char *argv[]) {
    srand(time(0));
    if (argc < 2) {
        fprintf(stderr, "Usage: %s fs-image\n", argv[0]);
        exit(1);
    }

    setbuf(stdout, NULL);

    assert(sizeof(struct fat32hdr) == 512); // defensive

    // map disk image to memory
    struct fat32hdr *hdr = map_disk(argv[1]);

    // 计算数据区起始扇区
    data_start_sec = hdr->BPB_RsvdSecCnt + hdr->BPB_NumFATs * hdr->BPB_FATSz32;
    // 数据区总簇数
    total_clusters = (hdr->BPB_TotSec32 - data_start_sec) / hdr->BPB_SecPerClus;
    // 每簇字节数
    byte_pre_clus = hdr->BPB_BytsPerSec * hdr->BPB_SecPerClus;

    for (u32 clus = 2; clus < total_clusters + 2; clus++) {
        int type = cluster_type(hdr, clus);
        if (type == CLUS_DENT) {
            int ndents = byte_pre_clus / sizeof(struct fat32dent);

            for (int d = 0; d < ndents; d++) {
                struct fat32dent *dent = (struct fat32dent *)cluster_to_sec(hdr, clus) + d;
                struct fat32ldent *ldent = (struct fat32ldent *)dent;
                if (ldent->LDIR_Attr == 0x0f) {
                    // 长文件名目录项，跳过
                    continue;
                }
                if (dent->DIR_Name[0] == 0x00 ||
                    dent->DIR_Name[0] == 0xe5 ||
                    dent->DIR_Attr & ATTR_HIDDEN) {
                    // 空目录项或已删除目录项，跳过
                    continue;
                }
                if (dent->DIR_Name[0] == '.') {
                    // 根目录或当前目录，跳过
                    continue;
                }

                u32 bmp_hdr_clus = dent->DIR_FstClusLO | (dent->DIR_FstClusHI << 16);
                struct bmphdr_t *bmphdr = (struct bmphdr_t *)cluster_to_sec(hdr, bmp_hdr_clus);
                int padding = 4 - (bmphdr->Width * 3) % 4;
                int width = bmphdr->Width;
                char fname[64];
                get_filename(dent, fname);

                if (cluster_type(hdr, bmp_hdr_clus) != CLUS_BMPHDR) {
                    printf("ffffffffffffffffffffffffffffffffffffffff    %s\n", fname);
                    continue;
                }

                // 保存临时文件
                char temp_file[] = "/tmp/covbmp_XXXXXX";
                int tmp_bmp_fd = mkstemp(temp_file);
                char newname[32];
                snprintf(newname, sizeof(newname), "%s.bmp", temp_file);
                rename(temp_file, newname);

                // 输出恢复的图片
                int len = 0;
                u8 buf[dent->DIR_FileSize + byte_pre_clus];

                u32 now_clus = bmp_hdr_clus;
                int exp_nxt_pad = 0;
                while (len < dent->DIR_FileSize) {
                    u8 *now_sec = cluster_to_sec(hdr, now_clus);

                    if (now_clus == bmp_hdr_clus) {
                        memcpy(buf, now_sec, byte_pre_clus);
                        exp_nxt_pad = (width * 3) + padding
                            - (byte_pre_clus - bmphdr->offset)
                            % ((width * 3) + padding);
                        len += byte_pre_clus;
                    } else {
                        if (cluster_type(hdr, now_clus) != CLUS_BMPDATA) {
                            now_clus = (now_clus - 1) % total_clusters + 2;
                            continue;
                        }

                        if (!is_continuity(hdr, now_clus, width, exp_nxt_pad)) {
                            now_clus = (now_clus - 1) % total_clusters + 2;
                            continue;
                        }

                        memcpy(buf + len, now_sec, byte_pre_clus);
                        exp_nxt_pad = (width * 3) + padding
                            - (byte_pre_clus - exp_nxt_pad)
                            % ((width * 3) + padding);
                        len += byte_pre_clus;
                    }
                    now_clus = (now_clus - 1) % total_clusters + 2;
                }

                write(tmp_bmp_fd, buf, dent->DIR_FileSize);
                close(tmp_bmp_fd);

                // 计算sha1sum
                char sha1sum[50];
                char cmd[64];
                snprintf(cmd, sizeof(cmd), "sha1sum %s", newname);
                FILE *fp = popen(cmd, "r");
                fscanf(fp, "%s", sha1sum);
                pclose(fp);
                sha1sum[40] = '\0';

                printf("%s    %s\n", sha1sum, fname);
                fflush(stdout);

                unlink(newname);
            }
        }
    }

    // file system traversal
    munmap(hdr, hdr->BPB_TotSec32 * hdr->BPB_BytsPerSec);
}

bool is_continuity(struct fat32hdr *hdr, u32 now_clus, u32 width, int nxt_pad) {
    char *now_sec = cluster_to_sec(hdr, now_clus);
    int padding = 4 - (width * 3 % 4);
    int flag = 1;
    for (int i = 1; i <= padding; i++) {
        if (now_sec[nxt_pad - i] != 0x00) {
            flag = 0;
        }
    }
    return flag;
}

void get_filename(struct fat32dent *dent, char *buf) {
    struct fat32ldent *ldent = (struct fat32ldent *)dent - 1;
    int len = 0;
    while (ldent->LDIR_Attr == 0x0f) {
        int is_end = 0;
        for (int i = 0; i < 5; i++) {
            if (ldent->LDIR_Name1[i] == 0) {
                is_end = 1;
                break;
            }
            buf[len++] = ldent->LDIR_Name1[i] & 0xff;
        }
        if (!is_end) {
            for (int i = 0; i < 6; i++) {
                if (ldent->LDIR_Name2[i] == 0) {
                    is_end = 1;
                    break;
                }
                buf[len++] = ldent->LDIR_Name2[i] & 0xff;
            }
        }
        if (!is_end) {
            for (int i = 0; i < 2; i++) {
                if (ldent->LDIR_Name3[i] == 0) {
                    is_end = 1;
                    break;
                }
                buf[len++] = ldent->LDIR_Name3[i] & 0xff;
            }
        }

        if (ldent->LDIR_Ord & 0x40) {
            buf[len] = '\0';
            break;
        }

        ldent--;
    }
}

int cluster_type(struct fat32hdr *hdr, u32 clus) {
    u8 *clus_addr = cluster_to_sec(hdr, clus);

    if (clus_addr[0] == 0x42 && clus_addr[1] == 0x4d) {
        // BMP 头部
        return CLUS_BMPHDR;
    }

    int bmp_cnt = 0;
    int is_null = 1;
    for (int i = 0; i < byte_pre_clus; i++) {
        if (clus_addr[i] != 0) {
            is_null = 0;
        }
        if (i % sizeof(struct fat32dent) == 0) {
            // 检查是否为目录项
            struct fat32dent *dent = (struct fat32dent *)(clus_addr + i);
            if ((dent->DIR_Name[8] == 'b' && dent->DIR_Name[9] == 'm' && dent->DIR_Name[10] == 'p') ||
                (dent->DIR_Name[8] == 'B' && dent->DIR_Name[9] == 'M' && dent->DIR_Name[10] == 'P')) {
                bmp_cnt++;
            }
        }
        if (bmp_cnt >= 2) {
            // 可能是目录项
            return CLUS_DENT;
        }
    }

    if (is_null) {
        // 空簇
        return CLUS_NULL;
    }

    // 可能是 BMP 数据
    return CLUS_BMPDATA;
}

void *cluster_to_sec(struct fat32hdr *hdr, int n) {
    u32 DataSec = hdr->BPB_RsvdSecCnt + hdr->BPB_NumFATs * hdr->BPB_FATSz32;
    DataSec += (n - 2) * hdr->BPB_SecPerClus;
    return ((void *)hdr) + DataSec * hdr->BPB_BytsPerSec;
}

void *map_disk(const char *fname) {
    int fd = open(fname, O_RDWR);

    if (fd < 0) {
        perror(fname);
        goto release;
    }

    off_t size = lseek(fd, 0, SEEK_END);
    if (size == -1) {
        perror(fname);
        goto release;
    }

    struct fat32hdr *hdr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
    if (hdr == (void *)-1) {
        goto release;
    }

    close(fd);

    if (hdr->Signature_word != 0xaa55 ||
            hdr->BPB_TotSec32 * hdr->BPB_BytsPerSec != size) {
        fprintf(stderr, "%s: Not a FAT file image\n", fname);
        goto release;
    }
    return hdr;

release:
    if (fd > 0) {
        close(fd);
    }
    exit(1);
}
