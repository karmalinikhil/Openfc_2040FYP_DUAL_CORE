/****************************************************************************
 * fs/vfs/fs_read.c
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <nuttx/config.h>

#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sched.h>
#include <assert.h>
#include <errno.h>

#include <nuttx/cancelpt.h>

#include "inode/inode.h"

#ifdef CONFIG_ARCH_CHIP_RP2040
extern void arm_lowputc(char ch);
#  define readprogress(c) arm_lowputc((char)(c))
#else
#  define readprogress(c)
#endif

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: file_read
 *
 * Description:
 *   file_read() is an internal OS interface.  It is functionally similar to
 *   the standard read() interface except:
 *
 *    - It does not modify the errno variable,
 *    - It is not a cancellation point,
 *    - It accepts a file structure instance instead of file descriptor.
 *
 * Input Parameters:
 *   filep  - File structure instance
 *   buf    - User-provided to save the data
 *   nbytes - The maximum size of the user-provided buffer
 *
 * Returned Value:
 *   The positive non-zero number of bytes read on success, 0 on if an
 *   end-of-file condition, or a negated errno value on any failure.
 *
 ****************************************************************************/

ssize_t file_read(FAR struct file *filep, FAR void *buf, size_t nbytes)
{
  FAR struct inode *inode;
  int ret = -EBADF;

  DEBUGASSERT(filep);
  inode = filep->f_inode;

  /* Was this file opened for read access? */

  if ((filep->f_oflags & O_RDOK) == 0)
    {
      if (nbytes >= sizeof(struct dirent))
        {
          readprogress('a');
        }
      /* No.. File is not read-able */

      ret = -EACCES;
    }

  /* Is a driver or mountpoint registered? If so, does it support the read
   * method?
   */

  else if (inode != NULL && inode->u.i_ops && inode->u.i_ops->read)
    {
      if (nbytes >= sizeof(struct dirent))
        {
          readprogress('b');
        }
      /* Yes.. then let it perform the read.  NOTE that for the case of the
       * mountpoint, we depend on the read methods being identical in
       * signature and position in the operations vtable.
       */

      ret = (int)inode->u.i_ops->read(filep,
                                     (FAR char *)buf,
                                     (size_t)nbytes);
    }
  else if (nbytes >= sizeof(struct dirent) && filep->f_priv != NULL)
    {
      /* Directory-stream fallback for RP2040 bring-up: if the descriptor
       * has lost direct inode read ops, attempt a dir-layer read via the
       * stored directory context in f_priv.
       */

      ret = dir_readentry(filep, (FAR char *)buf, nbytes);
      if (ret != -ENOTDIR)
        {
          if (nbytes >= sizeof(struct dirent))
            {
              readprogress('m');
            }
        }
      else
        {
          if (nbytes >= sizeof(struct dirent))
            {
              readprogress('c');
            }
        }
    }
#ifndef CONFIG_DISABLE_MOUNTPOINT
  else if (inode != NULL &&
           INODE_IS_MOUNTPT(inode) &&
           inode->u.i_mops != NULL &&
           inode->u.i_mops->readdir != NULL &&
           filep->f_priv != NULL &&
           nbytes >= sizeof(struct dirent))
    {
      FAR struct dirent *entry = (FAR struct dirent *)buf;

      readprogress('m');

      /* Fallback path: if an O_DIRECTORY descriptor still points to
       * a mountpoint inode, dispatch directory reads via readdir().
       */

      ret = inode->u.i_mops->readdir(inode,
                                     (FAR struct fs_dirent_s *)filep->f_priv,
                                     entry);
      if (ret >= 0)
        {
          ret = sizeof(struct dirent);
        }
    }
#endif
  else
    {
      if (nbytes >= sizeof(struct dirent))
        {
          readprogress('c');
        }
    }

  /* Return the number of bytes read (or possibly an error code) */

  return ret;
}

/****************************************************************************
 * Name: nx_read
 *
 * Description:
 *   nx_read() is an internal OS interface.  It is functionally similar to
 *   the standard read() interface except:
 *
 *    - It does not modify the errno variable, and
 *    - It is not a cancellation point.
 *
 * Input Parameters:
 *   fd     - File descriptor to read from
 *   buf    - User-provided to save the data
 *   nbytes - The maximum size of the user-provided buffer
 *
 * Returned Value:
 *   The positive non-zero number of bytes read on success, 0 on if an
 *   end-of-file condition, or a negated errno value on any failure.
 *
 ****************************************************************************/

ssize_t nx_read(int fd, FAR void *buf, size_t nbytes)
{
  FAR struct file *filep;
  ssize_t ret;

  if (nbytes >= sizeof(struct dirent))
    {
      readprogress('d');
    }

  /* First, get the file structure.  Note that on failure,
   * fs_getfilep() will return the errno.
   */

  ret = (ssize_t)fs_getfilep(fd, &filep);
  if (ret < 0)
    {
      if (nbytes >= sizeof(struct dirent))
        {
          readprogress('e');
        }
      return ret;
    }

  if (nbytes >= sizeof(struct dirent))
    {
      readprogress('f');
    }

#ifdef CONFIG_ARCH_CHIP_RP2040
  /* Directory fast path: for dirent-sized reads, prefer direct dir-layer
   * dispatch. This avoids fragile descriptor state observed in file_read()
   * during RP2040 SMP bring-up.
   */

  if (nbytes >= sizeof(struct dirent))
    {
      ret = dir_readentry(filep, (FAR char *)buf, nbytes);
      if (ret != -ENOTDIR)
        {
          readprogress('R');
          return ret;
        }
    }
#endif

  /* Then let file_read do all of the work. */

  return file_read(filep, buf, nbytes);
}

/****************************************************************************
 * Name: read
 *
 * Description:
 *   The standard, POSIX read interface.
 *
 * Input Parameters:
 *   fd     - File descriptor to read from
 *   buf    - User-provided to save the data
 *   nbytes - The maximum size of the user-provided buffer
 *
 * Returned Value:
 *   The positive non-zero number of bytes read on success, 0 on if an
 *   end-of-file condition, or -1 on failure with errno set appropriately.
 *
 ****************************************************************************/

ssize_t read(int fd, FAR void *buf, size_t nbytes)
{
  ssize_t ret;

  /* read() is a cancellation point */

  enter_cancellation_point();

  /* Let nx_read() do the real work */

  ret = nx_read(fd, buf, nbytes);
  if (ret < 0)
    {
      set_errno(-ret);
      ret = ERROR;
    }

  leave_cancellation_point();
  return ret;
}
