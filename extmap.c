/*
 * extmap - dump file extent layout via FS_IOC_FIEMAP
 *
 * prior art: Colin King's 2010 fiemap(1) demo.
 */

#define _FILE_OFFSET_BITS 64

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <inttypes.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

#include <linux/fs.h>
#include <linux/fiemap.h>

#define BATCH 32

struct flag_name {
	uint32_t bit;
	const char *name;
};

static const struct flag_name flag_names[] = {
	{ FIEMAP_EXTENT_LAST,           "last" },
	{ FIEMAP_EXTENT_UNKNOWN,        "unknown" },
	{ FIEMAP_EXTENT_DELALLOC,       "delalloc" },
	{ FIEMAP_EXTENT_ENCODED,        "encoded" },
	{ FIEMAP_EXTENT_DATA_ENCRYPTED, "encrypted" },
	{ FIEMAP_EXTENT_NOT_ALIGNED,    "unaligned" },
	{ FIEMAP_EXTENT_DATA_INLINE,    "inline" },
	{ FIEMAP_EXTENT_DATA_TAIL,      "tail" },
	{ FIEMAP_EXTENT_UNWRITTEN,      "unwritten" },
	{ FIEMAP_EXTENT_MERGED,         "merged" },
	{ FIEMAP_EXTENT_SHARED,         "shared" },
};

static void print_flags(uint32_t flags)
{
	int first = 1;
	for (size_t i = 0; i < sizeof(flag_names) / sizeof(flag_names[0]); i++) {
		if (flags & flag_names[i].bit) {
			printf("%s%s", first ? "" : ",", flag_names[i].name);
			first = 0;
			flags &= ~flag_names[i].bit;
		}
	}
	if (flags)
		printf("%s0x%x", first ? "" : ",", flags);
	else if (first)
		printf("-");
}

static int dump(const char *path)
{
	int fd = open(path, O_RDONLY);
	if (fd < 0) {
		fprintf(stderr, "extmap: %s: %s\n", path, strerror(errno));
		return -1;
	}

	struct stat st;
	if (fstat(fd, &st) < 0) {
		fprintf(stderr, "extmap: %s: fstat: %s\n", path, strerror(errno));
		close(fd);
		return -1;
	}
	if (!S_ISREG(st.st_mode)) {
		fprintf(stderr, "extmap: %s: not a regular file\n", path);
		close(fd);
		return -1;
	}

	size_t bufsz = sizeof(struct fiemap) + BATCH * sizeof(struct fiemap_extent);
	struct fiemap *fm = malloc(bufsz);
	if (!fm) {
		fprintf(stderr, "extmap: out of memory\n");
		close(fd);
		return -1;
	}

	printf("%s (%" PRIu64 " bytes):\n", path, (uint64_t)st.st_size);
	printf("#       Logical          Physical         Length           Flags\n");

	uint64_t pos = 0;
	int idx = 0;
	int done = 0;

	while (!done) {
		memset(fm, 0, bufsz);
		fm->fm_start = pos;
		fm->fm_length = ~0ULL;
		fm->fm_flags = FIEMAP_FLAG_SYNC;
		fm->fm_extent_count = BATCH;

		if (ioctl(fd, FS_IOC_FIEMAP, fm) < 0) {
			fprintf(stderr, "extmap: %s: FS_IOC_FIEMAP: %s\n",
				path, strerror(errno));
			free(fm);
			close(fd);
			return -1;
		}

		if (fm->fm_mapped_extents == 0)
			break;

		for (uint32_t i = 0; i < fm->fm_mapped_extents; i++) {
			struct fiemap_extent *e = &fm->fm_extents[i];
			printf("%-7d %-16" PRIx64 " %-16" PRIx64 " %-16" PRIx64 " ",
				idx++,
				(uint64_t)e->fe_logical,
				(uint64_t)e->fe_physical,
				(uint64_t)e->fe_length);
			print_flags(e->fe_flags);
			printf("\n");
			if (e->fe_flags & FIEMAP_EXTENT_LAST) {
				done = 1;
				break;
			}
		}

		if (!done) {
			struct fiemap_extent *last =
				&fm->fm_extents[fm->fm_mapped_extents - 1];
			uint64_t next = last->fe_logical + last->fe_length;
			if (next <= pos)
				break;
			pos = next;
		}
	}

	if (idx == 0)
		printf("(no extents)\n");

	free(fm);
	close(fd);
	return 0;
}

int main(int argc, char **argv)
{
	if (argc < 2) {
		fprintf(stderr, "usage: %s FILE...\n", argv[0]);
		return 2;
	}

	int rc = 0;
	for (int i = 1; i < argc; i++) {
		if (dump(argv[i]) < 0)
			rc = 1;
	}
	return rc;
}
