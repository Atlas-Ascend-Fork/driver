/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include <linux/limits.h>

#include "dcmi_log.h"
#include "dcmi_symbol_control.h"
#include "subprocess.h"

#define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))

#define min(a, b) ((a) < (b) ? (a) : (b))

#ifdef __linux
static const char *validate_redirect_stderr(const char *stderr_path)
{
    const char *whitelists[] = {
        "/dev/null",
        "/dev/stdout",
        "/dev/stderr",
    };

    if (stderr_path == NULL) {
        return "/dev/null";
    }
    for (int i = 0; i < (int)ARRAY_SIZE(whitelists); ++i) {
        if (strcmp(whitelists[i], stderr_path) == 0) {
            return stderr_path;
        }
    }
    if (strncmp(stderr_path, "/tmp/", sizeof("/tmp/") - 1) == 0) {
        /* 只允许 /tmp 目录下直接包含的文件路径 */
        if (!strchr(stderr_path + sizeof("/tmp/") - 1, '/')) {
            return stderr_path;
        }
    }

    gplog(LOG_ERR, "Redirect stderr to '%s' is not allowed", stderr_path);
    return NULL;
}

static int replace_child_process(const char *file, const char *const argv[], int stdout_fd, const char *redirect_stderr)
{
    // 重定向 stdout 到管道写端
    if (dup2(stdout_fd, STDOUT_FILENO) < 0) {
        close(stdout_fd);
        gplog(LOG_ERR, "dup2 stdout failed: %s", strerror(errno));
        return 1;
    }
    close(stdout_fd);

    int stderr_fd = open(redirect_stderr, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (stderr_fd < 0) {
        gplog(LOG_ERR, "open stderr path '%s' failed: %s", redirect_stderr, strerror(errno));
        return 1;
    }
    if (dup2(stderr_fd, STDERR_FILENO) < 0) {
        close(stderr_fd);
        gplog(LOG_ERR, "dup2 stderr failed: %s", strerror(errno));
        return 1;
    }
    close(stderr_fd);

    execvp(file, (char *const *)argv);
    gplog(LOG_ERR, "execvp(%s) failed: %s", file, strerror(errno));
    return SYSERR_COMMAND_NOT_FOUND;
}

static int read_child_stdout(int fd, process_result_t *pr)
{
    bool capture_output = pr->output.data != NULL && pr->output.size > 0;
    char *buffer = malloc(PIPE_BUF);
    char *bufptr;
    size_t bufsiz;
    ssize_t n;

    pr->output.length = 0;
    if (buffer == NULL) {
        gplog(LOG_ERR, "Out of memory. (malloc_size=%zu)", PIPE_BUF);
        return -1;
    }

    do {
        if (capture_output && pr->output.length < pr->output.size) {
            bufptr = pr->output.data + pr->output.length;
            bufsiz = pr->output.size - pr->output.length;
        } else {
            bufptr = buffer;
            bufsiz = PIPE_BUF;
        }
        n = read(fd, bufptr, bufsiz);
        if (n < 0) {
            free(buffer);
            return -1;
        }
        pr->output.length += n;
    } while (n > 0);

    if (capture_output) {
        pr->output.data[min(pr->output.length, pr->output.size - 1)] = '\0';
    }

    free(buffer);
    return 0;
}

static int fork_exec(const char *file, const char *const argv[], process_result_t *result, const char *redirect_stderr)
{
    int stdout_pipe[2];
    int err, ret, sig;
    int status;
    pid_t pid;

    redirect_stderr = validate_redirect_stderr(redirect_stderr);
    if (redirect_stderr == NULL) {
        return -EINVAL;
    }

    if (pipe(stdout_pipe) == -1) {
        gplog(LOG_ERR, "pipe failed: %s", strerror(errno));
        return -1;
    }

    if ((pid = fork()) < 0) {
        gplog(LOG_ERR, "fork failed: %s", strerror(errno));
        close(stdout_pipe[0]);
        close(stdout_pipe[1]);
        return -1;
    }

    if (pid == 0) {
        // 子进程: 关闭读端，替换进程
        close(stdout_pipe[0]);
        ret = replace_child_process(file, argv, stdout_pipe[1], redirect_stderr);
        exit(ret);
    }

    // 父进程: 关闭写端
    close(stdout_pipe[1]);
    ret = read_child_stdout(stdout_pipe[0], result);
    err = errno;
    close(stdout_pipe[0]);
    if (ret < 0) {
        gplog(LOG_ERR, "read child output failed: %s", strerror(err));
    }

    (void)waitpid(pid, &status, 0);
    if (WIFEXITED(status)) {
        result->status = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        sig = WTERMSIG(status);
        result->status = 0x80 + sig;
        gplog(LOG_INFO, "Child process terminated by signal %d", sig);
    } else {
        result->status = -1; /* should not happen */
        gplog(LOG_INFO, "Child process exited abnormally (status=0x%08x)", status);
    }

    return 0;
}
#endif

#define RETURN_ON_NULL(ret, argn)                            \
    do {                                                     \
        if ((argn) == NULL) {                                \
            gplog(LOG_ERR, "Parameter '%s' is NULL", #argn); \
            return (ret);                                    \
        }                                                    \
    } while (0)

DCMIDLL_HIDDEN int run_cmd(const char *file, const char *const argv[], process_result_t *result,
                           const char *redirect_stderr)
{
#ifdef __linux
    RETURN_ON_NULL(-EINVAL, file);
    RETURN_ON_NULL(-EINVAL, argv);
    RETURN_ON_NULL(-EINVAL, result);
    return fork_exec(file, argv, result, redirect_stderr);
#else
    return -ENOTSUP;
#endif
}

DCMIDLL_HIDDEN int run_shell(const char *cmd, process_result_t *result, const char *redirect_stderr)
{
#ifdef __linux
    RETURN_ON_NULL(-EINVAL, cmd);
    RETURN_ON_NULL(-EINVAL, result);
    const char *const argv[] = {"/bin/sh", "-c", cmd, NULL};
    return fork_exec(argv[0], argv, result, redirect_stderr);
#else
    return -ENOTSUP;
#endif
}
