#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#include "stream.h"
#include "util.h"

#define FILE_NAME_LEN (16)
#define PATH_NAME_LEN (16)
#define MAX_MEM_SIZE (1 << 12)  // 4096 Bytes
#define START_MEM_SIZE (1 << 7) // 256 Bytes
#define STREAM_TMP_DIR "./tmp"

// Enum to distinguish between different stream sources
enum StreamType
{
    MEM_ST,
    FILE_ST
};

// track stream file numbers
int stream_file_no = 1;

struct Stream
{
    /*
        The type of stream. This is an enum of type `StreamType`,
        used to distinguish between different stream src.
    */
    enum StreamType type;

    //  source of the stream data.
    union
    {
        void *addr;
        char filename[FILE_NAME_LEN];
    } src;

    uint srclen; // size of addr buffer
    uint read_bytes;
    uint datasize; // The total size of the data in the stream, measured in bytes.
};

void _stream_mem_to_file(Stream *stream);

Stream *stream_open(int size)
{
    Stream *stream = (Stream *)malloc(sizeof(Stream));



    stream->type = MEM_ST;
    // stream->src.addr = malloc(max(START_MEM_SIZE, min(size, MAX_MEM_SIZE)));
    stream->srclen = max(START_MEM_SIZE, min(size, MAX_MEM_SIZE));
    stream->read_bytes = 0;
    stream->datasize = 0;
    return stream;
}

int stream_read(Stream *stream, void *buf, uint bufsize)
{

    if (stream == NULL || buf == NULL)
        return -1;

    int stream_fd;
    char stream_file[FILE_NAME_LEN + PATH_NAME_LEN];
    uchar *databuf = (uchar *)buf;
    int bytes_to_read = min(stream->datasize - stream->read_bytes, bufsize);

    if (bytes_to_read <= 0)
        return 0;

    if (stream->type == MEM_ST)
        memmove(buf, ((uchar *)stream->src.addr + stream->read_bytes), bytes_to_read);
    else
    {
        sprintf(stream_file, "%s/%s", STREAM_TMP_DIR, stream->src.filename);
        if ((stream_fd = open(stream_file, O_RDONLY)) < 0)
            return -1;
        lseek(stream_fd, stream->read_bytes, SEEK_SET);
        if ((bytes_to_read = read(stream_fd, buf, bufsize)) < 0)
        {
            close(stream_fd);
            return -1;
        }

        close(stream_fd);
    }
    return bytes_to_read;
}

int stream_write(Stream *stream, void *buf, uint bufdata_size)
{

    char stream_file[FILE_NAME_LEN + PATH_NAME_LEN];
    int stream_fd;

    if (stream == NULL || buf == NULL)
        return -1;

    if ((stream->type == MEM_ST) && ((stream->datasize + bufdata_size) > MAX_MEM_SIZE))
        _stream_mem_to_file(stream);

    if (stream->type == MEM_ST)
    {
        memmove((uchar *)stream->src.addr + stream->datasize, buf, bufdata_size);
    }
    else
    {

        sprintf(stream_file, "%s/%s", STREAM_TMP_DIR, stream->src.filename);
        if ((stream_fd = open(stream_file, O_RDWR | O_APPEND | O_CREAT)) < 0)
            return -1;

        stream->datasize += write(stream_fd, buf, bufdata_size);

        close(stream_fd);
    }
}

void _stream_mem_to_file(Stream *stream)
{
    char stream_file[PATH_NAME_LEN + FILE_NAME_LEN];
    int stream_fd;

    sprintf(stream_file, "%s/%d", STREAM_TMP_DIR, stream_file_no);
    if ((stream_fd = open(stream_file, O_RDWR | O_APPEND | O_CREAT)) < 0)
        return;

    write(stream_fd, stream->src.addr, stream->datasize);
    stream->type = FILE_ST;
    free(stream->src.addr);
    sprintf(stream->src.filename, "%d", stream_file_no++);
    close(stream_fd);
}

#include <stdio.h>
#include <stdlib.h>

typedef struct Stream {
    // Function pointers for operations on the stream
    size_t (*read)(struct Stream* stream, void* buffer, size_t size);
    size_t (*write)(struct Stream* stream, const void* buffer, size_t size);
    int (*close)(struct Stream* stream);
} Stream;

// Define a simple file stream implementation
typedef struct FileStream {
    Stream base;
    FILE* file;
} FileStream;

// File stream read implementation
size_t file_read(Stream* stream, void* buffer, size_t size) {
    FileStream* fs = (FileStream*)stream;
    return fread(buffer, 1, size, fs->file);
}

// File stream write implementation
size_t file_write(Stream* stream, const void* buffer, size_t size) {
    FileStream* fs = (FileStream*)stream;
    return fwrite(buffer, 1, size, fs->file);
}

// File stream close implementation
int file_close(Stream* stream) {
    FileStream* fs = (FileStream*)stream;
    int result = fclose(fs->file);
    free(fs);
    return result;
}

// Constructor for creating a file stream
FileStream* create_file_stream(const char* filename, const char* mode) {
    FileStream* fs = (FileStream*)malloc(sizeof(FileStream));
    fs->file = fopen(filename, mode);
    if (!fs->file) {
        free(fs);
        return NULL;
    }

    fs->base.read = file_read;
    fs->base.write = file_write;
    fs->base.close = file_close;

    return fs;
}

// Example usage
int main() {
    // Create a file stream for reading and writing
    FileStream* fs = create_file_stream("example.txt", "w+");
    if (!fs) {
        perror("Failed to open file");
        return 1;
    }

    const char* data = "Hello, Stream Interface!";
    fs->base.write((Stream*)fs, data, strlen(data));

    // Reset file position to read what we wrote
    fseek(fs->file, 0, SEEK_SET);

    char buffer[50];
    fs->base.read((Stream*)fs, buffer, sizeof(buffer));
    printf("Read from stream: %s\n", buffer);

    // Close the stream
    fs->base.close((Stream*)fs);
    return 0;
}
