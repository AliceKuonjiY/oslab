#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/file.h>
#include <kvdb.h>
#include <sys/mman.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static u32 hash(const char *str) {
    u32 res = 0;
    int len = strlen(str);
    for (int i = 0; i < len; i++) {
        res = res * 114514 + str[i];
    }
    return res;
}

static int write_log(struct kvdb_t *db, const char *key, const char *value) {
    struct kvdbhdr_t *hdr = mmap(NULL, KVDB_DBFILE_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, db->fd, 0);
    if (hdr == (void *)-1) {
        return -1;
    }

    if (hdr->log_count == KVDB_BASEDATA_SIZE / KVDB_LOG_SIZE) {
        hdr->log_count = 0;
    }

    struct kvdblog_t *log = (void *)hdr + hdr->log_offset + hdr->log_count * KVDB_LOG_SIZE;
    log->finished = 0;
    strcpy(log->key, key);
    strcpy(log->value, value);
    // msync(log, KVDB_LOG_SIZE, MS_SYNC);
    hdr->log_count++;
    // msync(hdr, KVDB_HDR_SIZE, MS_SYNC);

    int log_id = hdr->log_count - 1;

    munmap(hdr, KVDB_DBFILE_SIZE);
    return log_id;
}

static int write_disk(struct kvdb_t *db, int log_id) {
    struct kvdbhdr_t *hdr = mmap(NULL, KVDB_DBFILE_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, db->fd, 0);
    if (hdr == (void *)-1) {
        return -1;
    }

    struct kvdblog_t *log = (void *)hdr + hdr->log_offset + log_id * KVDB_LOG_SIZE;
    u32 key_hash = hash(log->key);
    struct kvdbindex_t *index = (void *)hdr + hdr->index_offset;
    int flag = -1;
    for (int i = 1; i <= hdr->index_count; i++) {
        if (index->key_hash == key_hash) {
            flag = index->record_id;
            break;
        }
        index++;
    }

    if (flag != -1) {
        struct kvdbrecord_t *record = (void *)hdr + hdr->record_offset + flag * KVDB_RECORD_SIZE;
        strcpy(record->value, log->value);
        // msync(record, KVDB_RECORD_SIZE, MS_SYNC);
    } else {
        struct kvdbrecord_t *record = (void *)hdr + hdr->record_offset + hdr->record_count * KVDB_RECORD_SIZE;
        strcpy(record->key, log->key);
        strcpy(record->value, log->value);
        // msync(record, KVDB_RECORD_SIZE, MS_SYNC);
        index->key_hash = key_hash;
        index->record_id = hdr->record_count;
        // msync(index, KVDB_INDEX_SIZE, MS_SYNC);
        hdr->record_count++;
        hdr->index_count++;
        // msync(hdr, KVDB_HDR_SIZE, MS_SYNC);
    }

    log->finished = 1;
    // msync(log, KVDB_LOG_SIZE, MS_SYNC);

    munmap(hdr, KVDB_DBFILE_SIZE);
    return 0;
}

int kvdb_open(struct kvdb_t *db, const char *path) {
    #ifdef MULTY_THREAD
    pthread_mutex_lock(&lock);
    #endif

    int dbfd = open(path, O_CREAT | O_RDWR, 0666);
    if (dbfd < 0) {
        perror(path);
        #ifdef MULTY_THREAD
        pthread_mutex_unlock(&lock);
        #endif
        return -1;
    }

    db->path = path;
    db->fd = dbfd;

    #ifdef MULTY_THREAD
    flock(dbfd, LOCK_EX);
    #endif

    off_t size = lseek(dbfd, 0, SEEK_END);
    if (size == -1) {
        perror(path);
        #ifdef MULTY_THREAD
        flock(dbfd, LOCK_UN);
        pthread_mutex_unlock(&lock);
        #endif
        return -1;
    }

    if (size == 0) {
        if (ftruncate(dbfd, KVDB_DBFILE_SIZE) == -1) {
            perror("ftruncate");
            #ifdef MULTY_THREAD
            flock(dbfd, LOCK_UN);
            pthread_mutex_unlock(&lock);
            #endif
            return -1;
        }
    }

    struct kvdbhdr_t *hdr = mmap(NULL, KVDB_DBFILE_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, dbfd, 0);
    if (hdr == (void *)-1) {
        #ifdef MULTY_THREAD
        flock(dbfd, LOCK_UN);
        pthread_mutex_unlock(&lock);
        #endif
        return -1;
    }

    if (size == 0) {
        *hdr = (struct kvdbhdr_t){
            0, 0, 0,
            KVDB_HDR_SIZE,
            KVDB_HDR_SIZE + KVDB_BASEDATA_SIZE,
            KVDB_HDR_SIZE + KVDB_BASEDATA_SIZE * 2
        };
        // msync(hdr, KVDB_HDR_SIZE, MS_SYNC);
    }

    struct kvdblog_t *log = (void *)hdr + hdr->log_offset;
    for (int i = 1; i <= hdr->log_count; i++) {
        if (log->finished == 0) {
            write_disk(db, i);
        }
        log++;
    }

    munmap(hdr, KVDB_DBFILE_SIZE);

    #ifdef MULTY_THREAD
    flock(dbfd, LOCK_UN);
    pthread_mutex_unlock(&lock);
    #endif

    return 0;
}

int kvdb_put(struct kvdb_t *db, const char *key, const char *value) {
    #ifdef MULTY_THREAD
    pthread_mutex_lock(&lock);
    flock(db->fd, LOCK_EX);
    #endif

    int log_id = write_log(db, key, value);
    if (log_id != -1) {
        int ret = write_disk(db, log_id);

        #ifdef MULTY_THREAD
        flock(db->fd, LOCK_UN);
        pthread_mutex_unlock(&lock);
        #endif

        return ret;
    } else {
        #ifdef MULTY_THREAD
        flock(db->fd, LOCK_UN);
        pthread_mutex_unlock(&lock);
        #endif

        return -1;
    }
}

int kvdb_get(struct kvdb_t *db, const char *key, char *buf, size_t length) {
    #ifdef MULTY_THREAD
    pthread_mutex_lock(&lock);
    flock(db->fd, LOCK_EX);
    #endif

    struct kvdbhdr_t *hdr = mmap(NULL, KVDB_DBFILE_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, db->fd, 0);
    if (hdr == (void *)-1) {
        #ifdef MULTY_THREAD
        flock(db->fd, LOCK_UN);
        pthread_mutex_unlock(&lock);
        #endif
        return -1;
    }

    u32 key_hash = hash(key);
    struct kvdbindex_t *index = (void *)hdr + hdr->index_offset;
    int flag = -1;
    for (int i = 1; i <= hdr->index_count; i++) {
        if (index->key_hash == key_hash) {
            struct kvdbrecord_t *record = (void *)hdr + hdr->record_offset + index->record_id * KVDB_RECORD_SIZE;
            flag = 0;
            if (buf != NULL) {
                for (int j = 0; j < length; j++) {
                    if (record->value[j] == '\0') {
                        break;
                    }
                    buf[j] = record->value[j];
                    flag++;
                }
                buf[flag] = '\0';
            }
            break;
        }
        index++;
    }

    munmap(hdr, KVDB_BASEDATA_SIZE);
    #ifdef MULTY_THREAD
    flock(db->fd, LOCK_UN);
    pthread_mutex_unlock(&lock);
    #endif

    return flag;
}

int kvdb_close(struct kvdb_t *db) {
    #ifdef MULTY_THREAD
    pthread_mutex_lock(&lock);
    #endif

    close(db->fd);

    #ifdef MULTY_THREAD
    pthread_mutex_unlock(&lock);
    #endif
    return 0;
}
