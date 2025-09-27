#include "dtypes.h"

#ifndef STREAM_H
#define STREAM_H

typedef struct Stream Stream;


/**
 * @brief Opens a new stream for reading and writing.
 *
 * @param size The initial size (in bytes) of the stream's buffer.  This parameter
 *             is advisory; A size of 0 may be used to indicate that the
 *             stream should start with a small, dynamically allocated buffer.
 * 
 * @return A pointer to the newly created Stream object on success.  Returns NULL
 *         if an error occurs during stream creation.
 *
 * @note The caller is responsible for eventually closing the stream using
 *       `stream_close()` to release any allocated resources.  Failure to do so
 *       may result in memory leaks or other resource exhaustion.  The initial
 *       contents of the stream are undefined.
 */
Stream *stream_open(uint size);


/**
 * @brief Reads data from a stream into a buffer.
 *
 * This function reads data from the specified stream into the provided buffer.
 * The amount of data read is determined by the smaller of rovided buffer size, 
 * and the amount of data remaining in the current chunk. During Successive calls,
 * Data is read sequentially, chunk by chunk.
 * 
 * @param stream A pointer to the Stream structure representing the stream to read from. 
 * @param buf A pointer to the buffer where the read data will be stored.
 *            The buf should be valid for the specified 'size' bytes.
 * @param size Size of buffer
 *
 * @return The number of bytes actually read from the stream and stored in the
 *         'data' buffer.  This can be less than 'size' if the end of the stream
 *         reach. Returns -1 if an error occurs.
 *
 * @note The caller is responsible for ensuring that the 'stream' is valid and
 *       that the buffer is large enough to hold the potential data.
 */
int stream_read(Stream *stream, void *buf, uint size);


/**
 * @brief Writes data to a stream.
 *
 * This function writes a specified number of bytes from a buffer to a stream.
 *
 * @param stream A pointer to the Stream structure representing the stream to write to.
 * @param buf A pointer to the buffer containing the data to be written.
 *            The buf should be valid for the specified 'size' bytes.
 * @param size The number of bytes to write from the buffer to the stream.

 * @return The number of bytes actually written to the stream.  This may be less than
 *         'size' if an error occurs or if the stream is unable to accept all the data.

 * @note It is the responsibility of the caller to ensure that the 'stream' is valid
 *       and that the buffer contains valid data for the specified 'size'.
 *       The caller should also check the return value to handle potential errors.
 */
int stream_write(Stream *stream, void *buf, uint size);


/**
 * @brief Closes a stream.
 *
 * This function closes the specified stream, releasing any associated resources.
 *
 * @param stream A pointer to the Stream structure representing the stream to close.
 *               It is assumed that the Stream structure has been properly initialized 
 * before calling this
 *               function.  Passing a NULL 'stream' pointer is undefined behavior.
 *
 * @return 0 on successful closure of the stream.  -1 is returned if an error occurs
 *         during the closing process.  Check `errno` for more details about the
 *         specific error.  Possible errors include:
 *         - `EBADF`: The file descriptor associated with the stream is invalid.
 *         - `EINTR`: The close operation was interrupted by a signal.
 *         - Other system-specific errors.
 *
 * @note It is the responsibility of the caller to ensure that the 'stream' is valid.
 *       After calling this function, the caller should not attempt to use the
 *       stream again.  It is safe to call `stream_close()` multiple times on the
 *       same stream; subsequent calls will have no effect (or may return an error
 *       if the underlying resource has already been closed).
 */
int stream_close(Stream *stream);

#endif