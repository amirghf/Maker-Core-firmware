#pragma once
// File system (FatFs) independent interface. No ST or ff.h headers included here.
#include <stdint.h>

#ifdef __cplusplus
namespace mc {

enum class FsVolume : uint8_t {
    Sd  = 0,
    Usb = 1
};

// Initializes and mounts drive (SD or USB). true = success.
bool mc_fs_mount(FsVolume v);

// Releases (unmounts) drive.
void mc_fs_unmount(FsVolume v);

// Manual release of drive by user (M22), preventing auto-mount until M21 or new card inserted.
void mc_fs_user_release(FsVolume v);

// Resets mount retry count and state.
void mc_fs_mount_reset_retry();

// Is drive mounted?
bool mc_fs_is_mounted(FsVolume v);

// Is media (SD card or USB flash) inserted? (step 12.8)
bool mc_fs_media_present(FsVolume v);

// Has mount attempts failed and been abandoned? (step 12.8)
bool mc_fs_mount_failed(FsVolume v);

// Opens drive root directory for scanning. true = success.
bool mc_fs_dir_open(FsVolume v);

// Gets next file or directory entry. false = done or error.
bool mc_fs_dir_next(char* name, uint16_t cap, uint32_t* size, bool* is_dir);

// Closes opened directory.
void mc_fs_dir_close();

// Write and re-read test for test file MCTEST.TXT. true = success.
bool mc_fs_test_write(FsVolume v);

// Drive free space in MB.
uint32_t mc_fs_free_mb(FsVolume v);

// File management for file printing (SD or USB) (step 12.3)
bool     mc_fs_file_open(FsVolume v, const char* name);
int32_t  mc_fs_file_read(uint8_t* buf, uint16_t cap);
bool     mc_fs_file_seek(uint32_t pos);
uint32_t mc_fs_file_size();
uint32_t mc_fs_file_pos();
bool     mc_fs_file_is_open();
void     mc_fs_file_close();

// Monitoring task and file system debug request processing (registered in scheduler).
void mc_fs_poll();

}  // namespace mc
#endif
