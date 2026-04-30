#include "http.h"

#include <dirent.h>

#include <span>
#include <string>

#include "subprojects/cpp-httplib/httplib.h"
#include "util.h"

const char* SERVER_HOST = "nerc.itmo.ru";
const int SERVER_PORT = 80;

void fill_stat(struct stat& s, entry_info* dirs) {
  s.st_ino = dirs->ino;
  bool is_dir = dirs->entry_type == DT_DIR;

  size_t size = 0;

  if (!is_dir) {
    char string_ino[21];
    const char* token = getenv("NETWORKFS_TOKEN");
    char buf[BUFSIZ];

    ino_to_string(string_ino, s.st_ino);

    std::vector<std::pair<std::string, std::string>> a{{"inode", string_ino}};

    networkfs_http_call(token, "read", buf, sizeof(buf), a);

    content* file_content = reinterpret_cast<content*>(buf);

    size = file_content->content_length;
  }

  s.st_mode = is_dir ? S_IFDIR | 0755 : S_IFREG | 0644;
  s.st_size = size;
  s.st_nlink = is_dir ? 2 : 1;
  s.st_uid = getuid();
  s.st_gid = getgid();
}

void fill_stat(struct stat& s, entries* dirs, size_t num) {
  s.st_ino = dirs->entries[num].ino;
  bool is_dir = dirs->entries[num].entry_type == DT_DIR;

  size_t size = 0;

  if (!is_dir) {
    char string_ino[21];
    const char* token = getenv("NETWORKFS_TOKEN");
    char buf[BUFSIZ];

    ino_to_string(string_ino, s.st_ino);

    std::vector<std::pair<std::string, std::string>> a{{"inode", string_ino}};

    networkfs_http_call(token, "read", buf, sizeof(buf), a);

    content* file_content = reinterpret_cast<content*>(buf);

    size = file_content->content_length;
  }

  s.st_mode = is_dir ? S_IFDIR | 0755 : S_IFREG | 0644;
  s.st_size = size;
  s.st_nlink = is_dir ? 2 : 1;
  s.st_uid = getuid();
  s.st_gid = getgid();
}

void fill_stat(struct stat& s, ino_t ino, mode_t mode, std::string type,
               size_t size) {
  s.st_ino = ino;
  bool is_dir = type == "directory";
  s.st_mode = is_dir ? S_IFDIR | mode : S_IFREG | mode;
  s.st_size = is_dir ? 4096 : size;
  s.st_nlink = is_dir ? 2 : 1;
  s.st_uid = getuid();
  s.st_gid = getgid();
}

void fill_stat(struct stat& s, ino_t ino) {
  char string_ino[21];
  const char* token = getenv("NETWORKFS_TOKEN");
  char buf[BUFSIZ];

  ino_to_string(string_ino, s.st_ino);

  std::vector<std::pair<std::string, std::string>> a{{"inode", string_ino}};

  networkfs_http_call(token, "read", buf, sizeof(buf), a);

  content* file_content = reinterpret_cast<content*>(buf);

  size_t size = file_content->content_length;

  s.st_size = size;
  s.st_ino = ino;
  s.st_mode = S_IFREG | 0755;
  s.st_nlink = 2;
  s.st_uid = getuid();
  s.st_gid = getgid();
}

int64_t networkfs_http_call(
    const char* token, const char* method, char* response_buffer,
    size_t buffer_size,
    std::span<const std::pair<std::string, std::string>> args) {
  httplib::Client cli(SERVER_HOST, SERVER_PORT);
  cli.set_keep_alive(false);
  cli.set_connection_timeout(10);  // 10 seconds
  cli.set_read_timeout(10);        // 10 seconds
  cli.set_write_timeout(10);       // 10 seconds

  std::string path = "/teaching/os/networkfs/v1/";
  path += token;
  path += "/fs/";
  path += method;

  httplib::Params params;
  for (const auto& [key, value] : args) {
    params.emplace(key, value);
  }

  auto res = cli.Get(path.c_str(), params, httplib::Headers());

  if (!res) {
    switch (res.error()) {
      case httplib::Error::Connection:
        return -ESOCKNOCONNECT;
      case httplib::Error::Read:
        return -ESOCKNOMSGRECV;
      case httplib::Error::Write:
        return -ESOCKNOMSGSEND;
      default:
        return -EHTTPMALFORMED;
    }
  }

  if (res->status != 200) {
    return -EHTTPBADCODE;
  }

  if (res->body.size() < sizeof(int64_t)) {
    return -EPROTMALFORMED;
  }

  int64_t return_value;
  memcpy(&return_value, res->body.data(), sizeof(int64_t));

  size_t response_data_len = res->body.size() - sizeof(int64_t);
  if (response_data_len > buffer_size) {
    return -ENOSPC;
  }

  if (response_data_len > 0) {
    memcpy(response_buffer, res->body.data() + sizeof(int64_t),
           response_data_len);
  }

  return return_value;
}
