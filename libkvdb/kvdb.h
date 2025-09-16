#include <stddef.h>
#include <stdint.h>

#define MULTY_THREAD

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

// Modify this struct.
struct kvdb_t {
    const char *path;
    int fd;
};

struct kvdbhdr_t {
    u32 index_count;
    u32 record_count;
    u32 log_count;
    u32 index_offset;
    u32 record_offset;
    u32 log_offset;
};

struct kvdbindex_t {
    u32 key_hash;
    u32 record_id;
};

struct kvdbrecord_t {
    char key[128];
    char value[128];
};

struct kvdblog_t {
    u8 finished;
    char key[128];
    char value[128];
};

int kvdb_open(struct kvdb_t *db, const char *path);
int kvdb_put(struct kvdb_t *db, const char *key, const char *value);
int kvdb_get(struct kvdb_t *db, const char *key, char *buf, size_t length);
int kvdb_close(struct kvdb_t *db);

#define KVDB_BASEDATA_SIZE  (4096 * 1000)
#define KVDB_HDR_SIZE       sizeof(struct kvdbhdr_t)
#define KVDB_INDEX_SIZE     sizeof(struct kvdbindex_t)
#define KVDB_RECORD_SIZE    sizeof(struct kvdbrecord_t)
#define KVDB_LOG_SIZE       sizeof(struct kvdblog_t)
#define KVDB_DBFILE_SIZE    (KVDB_HDR_SIZE + KVDB_BASEDATA_SIZE * 3)

#define max(x, y) (x > y ? x : y)
