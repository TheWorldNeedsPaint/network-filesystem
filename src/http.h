#ifndef NETWORKFS_HTTP
#define NETWORKFS_HTTP

#include <cstdint>
#include <span>
#include <string>
#include <vector>

struct entry_info {
  unsigned char entry_type;  // DT_DIR (4) or DT_REG (8)
  ino_t ino;
};

struct entries {
  size_t entries_count;
  struct entry {
    unsigned char entry_type;  // DT_DIR (4) or DT_REG (8)
    ino_t ino;
    char name[256];
  } entries[16];
};

struct content {
  size_t content_length;
  char content[];
};

struct file_buffer {
  size_t size;
  std::vector<char> data;
};

void fill_stat(struct stat& s, entry_info* dirs);

void fill_stat(struct stat& s, entries* dirs, size_t num);

void fill_stat(struct stat& s, ino_t ino, mode_t mode, std::string type,
               size_t size = 0);

void fill_stat(struct stat& s, ino_t ino);

/**
 * networkfs_http_call - make a call to networkfs API.
 * @token:           Unique filesystem token.
 * @method:          API method name, e.g. "list" for fs.list.
 * @response_buffer: Pointer to memory space for writing the response.
 *                   There should be available at least @buffer_size bytes.
 * @args:            A vector of key-value pairs for the GET parameters.
 *
 * This method makes an HTTP call to networkfs API server and parses the result.
 *
 * Return:
 * * If HTTP session succeeds, returns `result->status`.
 *   `result->response` is written into @response_buffer.
 * * Otherwise, returns negated errno, either defined in `errno-base.h`
 *   or in `util.h`, and @response_buffer stays unaltered.
 */
int64_t networkfs_http_call(
    const char* token, const char* method, char* response_buffer,
    size_t buffer_size,
    std::span<const std::pair<std::string, std::string>> args);

#endif
