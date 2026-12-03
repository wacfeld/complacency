#include "chartdir.h"
#include "log.h"
#include "config.h"
#include "util.h"

#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>

// returns pointer to the last part of a path
// foo -> foo
// foo/bar -> bar
// foo/ -> [empty string]
static inline const char *tail(const char *path) {
    char *p = strrchr(path, '/');
    if(p == NULL) {
        return path;
    }
    return p+1;
}

// returns pointer to file extension
// foo.txt -> txt
// foo -> [empty string]
static inline const char *extension(const char *path) {
    char *p = strrchr(path, '.');
    if(p == NULL) {
        return path + strlen(path);
    }
    return p + 1;
}

// compare the magnitudes of the numbers at the start of two strings
static int strnum_cmp(const void *a, const void *b) {
    const char *sa = (const char *) a;
    const char *sb = (const char *) b;

    sa = tail(sa);
    sb = tail(sb);
    int num1=0, num2=0;
    while(*sa && *sa != '-') {
        num1 *= 10;
        num1 += *sa - '0';
        sa++;
    }
    while(*sb && *sb != '-') {
        num2 *= 10;
        num2 += *sb - '0';
        sb++;
    }

    return num1 - num2;
}

static int strcmp_wrapper(const void *a, const void * b) {
    return strcmp((const char *) a, (const char *) b);
}

// chart filenames must go [1 or more digits]-[nonempty name].txt
static inline bool valid_chartpath(const char *path) {
    const char *p = tail(path);
    const char *ext = strrchr(p, '.');

    // must start with number
    int n = strspn(p, "0123456789");
    if(n == 0) {
        return false;
    }
    p += n;

    // followed by hyphen
    if(*p != '-') {
        return false;
    }
    p++;

    // followed by name
    if(p == ext) {
        return false;
    }

    return true;
}

// assumes valid_chartpath(chartpath) == true
void write_chartname(char *dest, const char *chartpath) {
    const char *p = tail(chartpath);

    // skip leading number
    while(*p && isdigit(*p)) {
        p++;
    }

    // skip hyphen
    p++;

    int n = strcspn(p, ".");
    memcpy(dest, p, n);
    dest[n] = '\0';
}

static bool is_dir(char *path) {
    struct stat s;
    if(stat(path, &s) != 0) {
        log_msg("calling stat() on path %s failed!", path);
        return false;
    }

    if(s.st_mode & S_IFDIR) {
        return true;
    }
    return false;
}

// not all non-directories are files but oh well
static bool is_file(char *path) {
    struct stat s;
    if(stat(path, &s) != 0) {
        log_msg("calling stat() on path %s failed!", path);
        return false;
    }

    if(!(s.st_mode & S_IFDIR) && (s.st_mode & S_IFREG)) {
        return true;
    }
    return false;
}

// write files/directories under given path into `contents`
// dirs and files must be set to true for directories and files to be listed
// if ext is not NULL, only files with the given extension will be listed
// returns number of paths written, or -1 on failure
int list_contents_h(char *path, char (*contents)[MAX_PATH_LEN], int max, bool dirs, bool files, const char *ext) {
    if(strlen(path) + 1 > MAX_PATH_LEN) {
        log_msg("list_contents() expected path under %d characters, received %s\n", MAX_PATH_LEN, path);
        return -1;
    }

    struct dirent *dp;
    DIR *dfd = opendir(path);

    if(dfd == NULL) {
        log_msg("could not open directory %s!\n", path);
        return -1;
    }

    int i = 0;
    while((dp = readdir(dfd)) != NULL) {
        // ignore . and ..
        if(streq(dp->d_name, ".") || streq(dp->d_name, "..")) {
            continue;
        }

        // concatenate file name to path
        if(strlen(path) + strlen(dp->d_name) + 3 > MAX_PATH_LEN) {
            log_msg("path max length %d exceeded by %s/%s!", MAX_PATH_LEN, path, dp->d_name);
            closedir(dfd);
            return -1;
        }
        char fullpath[MAX_PATH_LEN*2+1];
        sprintf(fullpath, "%s/%s", path, dp->d_name);

        // skip files or directories if the flags say to
        if(!dirs && is_dir(fullpath)) {
            continue;
        }
        if(!files && is_file(fullpath)) {
            continue;
        }

        // if extension provided, skip files without the extension
        if(ext != NULL && is_file(fullpath)) {
            const char *p = extension(dp->d_name);
            if(!streq(p, ext)) {
                continue;
            }
        }

        if(i >= max) {
            log_msg("file max of %d reached when reading directory %s!\n", max, path);
            closedir(dfd);
            return -1;
        }

        strcpy(contents[i], fullpath);
        i++;
    }

    closedir(dfd);
    return i;
}

// wrapper for list_contents_h
int list_contents(char *path, char (*contents)[MAX_PATH_LEN], int max, const char *ext) {
    return list_contents_h(path, contents, max, true, true, ext);
}

// wrapper for list_contents_h
int list_files(char *path, char (*contents)[MAX_PATH_LEN], int max, const char *ext) {
    return list_contents_h(path, contents, max, false, true, ext);
}

// wrapper for list_contents_h
int list_dirs(char *path, char (*contents)[MAX_PATH_LEN], int max, const char *ext) {
    return list_contents_h(path, contents, max, true, false, ext);
}

// go through all the chart directories under `path` and record their contents to `cds`
int get_all_charts(char *path, chart_dir *cds, int max) {
    // get directory paths
    char dirpaths[MAX_CHARTDIRS][MAX_PATH_LEN];
    int num_dirs = list_dirs(path, dirpaths, max, NULL);
    if(num_dirs == -1) {
        log_msg("error when reading chart directories in %s!\n", path);
        return -1;
    }
    if(num_dirs == 0) {
        log_msg("no chart directories found in %s!\n", path);
        return -1;
    }

    // sort alphabetically
    qsort(dirpaths, num_dirs, sizeof(*dirpaths), strcmp_wrapper);

    // read em all
    int num_charts = 0;
    for(int i = 0; i < num_dirs; i++) {
        bool success = read_chart_dir(dirpaths[i], &cds[num_charts]);
        if(!success) {
            log_msg("error reading chart directory %s!\n", dirpaths[i]);
        }
        else {
            num_charts++;
        }
    }

    if(num_charts != num_dirs) {
        log_msg("%d charts failed to load!\n", num_dirs - num_charts);
    }

    return num_charts;
}

void parse_info(char *path, chart_dir *cd) {
    FILE *fp = fopen(path, "r");
    int c = fread(cd->info, 1, INFO_MAX, fp);

    if(ferror(fp)) {
        log_msg("error while reading info file %s; setting info to empty string\n");
        cd->info[0] = '\0';
    } else {
        cd->info[c] = '\0';
    }

    fclose(fp);
    fp = NULL;
}

// returns true on success, false on failure
bool read_chart_dir(char *path, chart_dir *cd) {
    cd->info[0] = '\0';

    if(strlen(path) + 1 > MAX_PATH_LEN) {
        log_msg("read_chart_dir() expected path under %d characters, received %s\n", MAX_PATH_LEN, path);
        return false;
    }

    // get the chart dir name
    strcpy(cd->name, tail(path));

    // list .wav files
    const char audio_ext[] = "wav";
    char files[MAX_CHARTS][MAX_PATH_LEN];
    int num_wav = list_files(path, files, 1, audio_ext);
    if(num_wav == -1) {
        log_msg("error when reading .%s files in %s!\n", audio_ext, path);
        log_msg("please make sure there is exactly one .%s file in the chart directory\n", audio_ext);
        return false;
    }
    if(num_wav == 0) {
        log_msg("no .%s files found in %s!\n", audio_ext, path);
        return false;
    }

    // write wav file path
    strcpy(cd->audio, files[0]);

    // list .txt files
    const char chart_ext[] = "txt";
    int num_txt = list_files(path, files, MAX_CHARTS, chart_ext);
    if(num_txt == -1) {
        log_msg("error when reading .%s files in %s!\n", chart_ext, path);
        return false;
    }

    // copy over the .txt files with valid chart names
    int num_charts = 0;
    for(int i = 0; i < num_txt; i++) {
        if(streq(tail(files[i]), "info.txt")) {
            parse_info(files[i], cd);
        }
        if(valid_chartpath(files[i])) {
            strcpy(cd->charts[num_charts], files[i]);
            num_charts++;
        }
    }
    if(num_charts == 0) {
        log_msg("no valid charts found in %s (%d other .txt files found)\n", path, num_txt);
        return false;
    }
    cd->num_charts = num_charts;

    // sort chart names by number
    qsort(cd->charts, num_charts, sizeof(*cd->charts), strnum_cmp);

    return true;
}

void populate_songlist(chart_dir *cds, int num, conf_t *conf) {
    conf->num_options = num;
    conf->val = 0;

    for(int i = 0; i < num; i++) {
        strcpy(conf->options[i], tail(cds[i].name));
    }
}

void populate_chartlist(chart_dir *cd, conf_t *conf) {
    conf->num_options = cd->num_charts;
    conf->val = 0;

    for(int i = 0; i < cd->num_charts; i++) {
        write_chartname(conf->options[i], cd->charts[i]);
    }
}
