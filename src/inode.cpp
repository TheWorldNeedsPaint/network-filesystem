#include "inode.h"

#define FUSE_USE_VERSION 317

#include <dirent.h>
#include <fuse_lowlevel.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <new>
#include <string>
#include <vector>

#include "http.h"
#include "util.h"

void networkfs_init(void* userdata, struct fuse_conn_info* conn) {
  (void)userdata;
  (void)conn;
  // TODO: Implement initialization if needed
}

void networkfs_destroy(void* private_data) {
  // Token string, which was allocated in main.
  free(private_data);
}

void networkfs_lookup(fuse_req_t req, fuse_ino_t parent, const char* name) {
  (void)parent;
  (void)name;
  // TODO: Implement lookup
  const char* token = getenv("NETWORKFS_TOKEN");
  char buf[BUFSIZ];
  char string_ino[21];

  ino_to_string(string_ino, parent);

  std::vector<std::pair<std::string, std::string>> a{{"parent", string_ino},
                                                     {"name", name}};

  int64_t res = networkfs_http_call(token, "lookup", buf, sizeof(buf), a);

  if (res) {
    fuse_reply_err(req, ENOENT);
    return;
  }
  entry_info* dirs = reinterpret_cast<entry_info*>(buf);

  fuse_entry_param e;

  e.ino = dirs->ino;
  fill_stat(e.attr, dirs);
  e.attr_timeout = 1.0;
  e.entry_timeout = 1.0;

  fuse_reply_entry(req, &e);
}

void networkfs_getattr(fuse_req_t req, fuse_ino_t ino,
                       struct fuse_file_info* fi) {
  (void)ino;
  (void)fi;
  // TODO: Implement getattr
  struct stat st;
  memset(&st, 0, sizeof(st));
  st.st_ino = ino;
  st.st_mode = S_IFDIR | 0755;
  st.st_nlink = 2;
  st.st_uid = getuid();
  st.st_gid = getgid();
  fuse_reply_attr(req, &st, 1.0);
  return;
  // fuse_reply_err(req, ENOENT);
}

void networkfs_iterate(fuse_req_t req, fuse_ino_t i_ino, size_t size, off_t off,
                       struct fuse_file_info* fi) {
  (void)i_ino;
  (void)size;
  (void)off;
  (void)fi;
  // TODO: Implement readdir
  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  char string_ino[21];
  ino_to_string(string_ino, i_ino);

  std::vector<std::pair<std::string, std::string>> a{{"inode", string_ino}};

  int64_t res = networkfs_http_call(token, "list", buf, sizeof(buf), a);

  if (res) {
    fuse_reply_err(req, ENOSYS);
    return;
  }

  entries* dirs = reinterpret_cast<entries*>(buf);

  std::vector<char> out_buf(size);
  size_t pos = 0;

  for (size_t i = off; i != dirs->entries_count; i++) {
    struct stat attr;
    fill_stat(attr, dirs, i);

    size_t needed = fuse_add_direntry(req, out_buf.data() + pos, size - pos,
                                      dirs->entries[i].name, &attr, i + 1);

    if (needed > size - pos) {
      break;
    }

    pos += needed;
  }
  fuse_reply_buf(req, out_buf.data(), pos);
}

void networkfs_create(fuse_req_t req, fuse_ino_t parent, const char* name,
                      mode_t mode, struct fuse_file_info* fi) {
  (void)parent;
  (void)name;
  (void)mode;
  (void)fi;
  // TODO: Implement create

  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  char string_ino[21];
  ino_to_string(string_ino, parent);

  std::vector<std::pair<std::string, std::string>> a{
      {"parent", string_ino}, {"name", name}, {"type", "file"}};

  int64_t res = networkfs_http_call(token, "create", buf, sizeof(buf), a);

  if (res) {
    fuse_reply_err(req, ENOSYS);
    return;
  }

  ino_t* ino = reinterpret_cast<ino_t*>(buf);

  fuse_entry_param e;

  e.ino = *ino;
  fill_stat(e.attr, *ino, mode, "file", 0);
  e.attr_timeout = 1.0;
  e.entry_timeout = 1.0;

  file_buffer* f_buf = new file_buffer;
  f_buf->size = 0;
  fi->fh = reinterpret_cast<uint64_t>(f_buf);

  fuse_reply_create(req, &e, fi);
}

void networkfs_unlink(fuse_req_t req, fuse_ino_t parent, const char* name) {
  (void)parent;
  (void)name;
  // TODO: Implement unlink

  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  char string_ino[21];
  ino_to_string(string_ino, parent);

  std::vector<std::pair<std::string, std::string>> a{{"parent", string_ino},
                                                     {"name", name}};

  int64_t res = networkfs_http_call(token, "unlink", buf, sizeof(buf), a);

  if (res) {
    fuse_reply_err(req, ENOSYS);
    return;
  }

  fuse_reply_err(req, 0);
}

void networkfs_mkdir(fuse_req_t req, fuse_ino_t parent, const char* name,
                     mode_t mode) {
  (void)parent;
  (void)name;
  (void)mode;
  // TODO: Implement mkdir
  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  char string_ino[21];
  ino_to_string(string_ino, parent);

  std::vector<std::pair<std::string, std::string>> a{
      {"parent", string_ino}, {"name", name}, {"type", "directory"}};

  int64_t res = networkfs_http_call(token, "create", buf, sizeof(buf), a);

  if (res) {
    fuse_reply_err(req, ENOSYS);
    return;
  }

  ino_t* ino = reinterpret_cast<ino_t*>(buf);

  fuse_entry_param e;

  e.ino = *ino;
  fill_stat(e.attr, *ino, mode, "directory");
  e.attr_timeout = 1.0;
  e.entry_timeout = 1.0;

  fuse_reply_entry(req, &e);
}

void networkfs_rmdir(fuse_req_t req, fuse_ino_t parent, const char* name) {
  (void)parent;
  (void)name;
  // TODO: Implement rmdir

  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  char string_ino[21];
  ino_to_string(string_ino, parent);

  std::vector<std::pair<std::string, std::string>> a{{"parent", string_ino},
                                                     {"name", name}};

  int64_t res = networkfs_http_call(token, "rmdir", buf, sizeof(buf), a);

  if (res) {
    fuse_reply_err(req, ENOSYS);
    return;
  }

  fuse_reply_err(req, 0);
}

void networkfs_open(fuse_req_t req, fuse_ino_t i_ino, fuse_file_info* fi) {
  (void)i_ino;
  (void)fi;
  // TODO: Implement open

  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  char string_ino[21];
  ino_to_string(string_ino, i_ino);

  std::vector<std::pair<std::string, std::string>> a{{"inode", string_ino}};

  int64_t res = networkfs_http_call(token, "read", buf, sizeof(buf), a);

  if (res) {
    fuse_reply_err(req, ENOSYS);
    return;
  }

  content* file_content = reinterpret_cast<content*>(buf);

  file_buffer* f_buf = new file_buffer;

  if (fi->flags & O_TRUNC) {
    f_buf->size = 0;
    f_buf->data.clear();
  } else {
    f_buf->size = file_content->content_length;
    f_buf->data.assign(file_content->content,
                       file_content->content + file_content->content_length);
  }

  fi->fh = reinterpret_cast<uint64_t>(f_buf);

  fuse_reply_open(req, fi);
}

void networkfs_release(fuse_req_t req, fuse_ino_t ino,
                       struct fuse_file_info* fi) {
  (void)ino;
  (void)fi;
  // TODO: Implement release

  file_buffer* f_buf = reinterpret_cast<file_buffer*>(fi->fh);
  delete f_buf;
  fi->fh = 0;

  fuse_reply_err(req, 0);
}

void networkfs_read(fuse_req_t req, fuse_ino_t ino, size_t size, off_t off,
                    struct fuse_file_info* fi) {
  (void)ino;
  (void)size;
  (void)off;
  (void)fi;
  // TODO: Implement read

  file_buffer* f_buf = reinterpret_cast<file_buffer*>(fi->fh);

  fuse_reply_buf(req, f_buf->data.data(), f_buf->size);
}

void networkfs_write(fuse_req_t req, fuse_ino_t ino, const char* buffer,
                     size_t size, off_t off, struct fuse_file_info* fi) {
  (void)ino;
  (void)buffer;
  (void)size;
  (void)off;
  (void)fi;
  // TODO: Implement write

  file_buffer* f_buf = reinterpret_cast<file_buffer*>(fi->fh);

  size_t curr_size = std::max(f_buf->size, off + size);

  if (size > 512) {
    fuse_reply_err(req, 6);
    return;
  }

  f_buf->size = curr_size;
  f_buf->data.resize(curr_size);

  memcpy(f_buf->data.data() + off, buffer, size);

  fuse_reply_write(req, size);
}

void networkfs_flush(fuse_req_t req, fuse_ino_t ino,
                     struct fuse_file_info* fi) {
  (void)ino;
  (void)fi;
  // TODO: Implement flush
  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  file_buffer* f_buf = reinterpret_cast<file_buffer*>(fi->fh);

  char string_ino[21];
  ino_to_string(string_ino, ino);

  std::vector<char> tmp = f_buf->data;
  tmp.push_back('\0');

  std::vector<std::pair<std::string, std::string>> a{{"inode", string_ino},
                                                     {"content", tmp.data()}};

  int64_t res = networkfs_http_call(token, "write", buf, sizeof(buf), a);
  fuse_reply_err(req, 0);
}

void networkfs_fsync(fuse_req_t req, fuse_ino_t ino, int datasync,
                     struct fuse_file_info* fi) {
  (void)ino;
  (void)datasync;
  (void)fi;
  // TODO: Implement fsync
  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  file_buffer* f_buf = reinterpret_cast<file_buffer*>(fi->fh);

  char string_ino[21];
  ino_to_string(string_ino, ino);

  std::vector<char> tmp = f_buf->data;
  tmp.push_back('\0');

  std::vector<std::pair<std::string, std::string>> a{{"inode", string_ino},
                                                     {"content", tmp.data()}};

  int64_t res = networkfs_http_call(token, "write", buf, sizeof(buf), a);
  fuse_reply_err(req, 0);
}

void networkfs_setattr(fuse_req_t req, fuse_ino_t ino, struct stat* attr,
                       int to_set, struct fuse_file_info* fi) {
  (void)ino;
  (void)attr;
  (void)to_set;
  (void)fi;
  // TODO: Implement setattr

  struct stat e;
  memset(&e, 0, sizeof(e));

  if (FUSE_SET_ATTR_MODE & to_set) {
    e.st_mode = attr->st_mode;
  } else {
    e.st_mode = S_IFREG | 0777;
  }
  if (FUSE_SET_ATTR_SIZE & to_set) {
    e.st_size = attr->st_size;
  }
  if (FUSE_SET_ATTR_ATIME & to_set) {
    e.st_atim = attr->st_atim;
  }
  if (FUSE_SET_ATTR_MTIME & to_set) {
    e.st_mtim = attr->st_mtim;
  }
  e.st_ino = ino;
  e.st_nlink = 1;
  e.st_uid = getuid();
  e.st_gid = getgid();

  fuse_reply_attr(req, &e, 1.0);
}

void networkfs_link(fuse_req_t req, fuse_ino_t ino, fuse_ino_t newparent,
                    const char* name) {
  (void)ino;
  (void)newparent;
  (void)name;
  // TODO: Implement link

  char buf[BUFSIZ];
  const char* token = getenv("NETWORKFS_TOKEN");

  char string_ino[21];
  char parent_ino[21];
  ino_to_string(string_ino, ino);
  ino_to_string(parent_ino, newparent);

  std::vector<std::pair<std::string, std::string>> a{
      {"source", string_ino}, {"parent", parent_ino}, {"name", name}};

  int64_t res = networkfs_http_call(token, "link", buf, sizeof(buf), a);

  if (res) {
    fuse_reply_err(req, ENOSYS);
    return;
  }

  fuse_entry_param e;

  e.ino = ino;
  fill_stat(e.attr, ino);
  e.attr_timeout = 1.0;
  e.entry_timeout = 1.0;

  fuse_reply_entry(req, &e);
}

void networkfs_forget(fuse_req_t req, fuse_ino_t ino, uint64_t nlookup) {
  (void)ino;
  (void)nlookup;
  fuse_reply_none(req);
}

const struct fuse_lowlevel_ops networkfs_oper = {
    .init = networkfs_init,
    .destroy = networkfs_destroy,
    .lookup = networkfs_lookup,
    .forget = networkfs_forget,
    .getattr = networkfs_getattr,
    .setattr = networkfs_setattr,
    .mkdir = networkfs_mkdir,
    .unlink = networkfs_unlink,
    .rmdir = networkfs_rmdir,
    .link = networkfs_link,
    .open = networkfs_open,
    .read = networkfs_read,
    .write = networkfs_write,
    .flush = networkfs_flush,
    .release = networkfs_release,
    .fsync = networkfs_fsync,
    .readdir = networkfs_iterate,
    .create = networkfs_create,
};