#define main mak4_main
#include "../src/mak4.c"
#undef main

#define CHECK(e) do { \
        if (!(e)) { \
                fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #e); \
                exit(1); \
        } \
} while (0)

static int
fixture(int argc, char **argv)
{
	const char *name = strrchr(argv[0], '/');
	const char *fail = getenv("MAK4_FIXTURE_FAIL");
	FILE *trace;
	int i;

	name = name ? name + 1 : argv[0];
	trace = fopen(getenv("MAK4_FIXTURE_TRACE"), "a");
	CHECK(trace);
	fprintf(trace, "%s", name);
	for (i = 1; i < argc; i++)
		fprintf(trace, "\t%s", argv[i]);
	fputc('\n', trace);
	CHECK(fclose(trace) == 0);
	if (!strcmp(name, "mak4-root")) {
		if (argc == 3)
			return 0;
		CHECK(argc > 3);
		execv(argv[3], argv + 3);
		return 127;
	}
	if (!strcmp(name, "inject.sh")) {
		CHECK(argc == 5);
		CHECK(write_text(argv[4], fail && !strcmp(fail, argv[1]) ?
		    "ERROR: fixture server failure\n" :
		    "PASS: fixture server\n") == 0);
		return fail && !strcmp(fail, argv[1]) ? 1 : 0;
	}
	if (!strcmp(name, "defaults")) {
		CHECK(argc >= 4);
		if (!strcmp(argv[3], "Absent"))
			return 1;
		if (!strcmp(argv[1], "write") && argc == 6 &&
		    !strcmp(argv[4], "-bool") &&
		    strcmp(argv[5], "true") && strcmp(argv[5], "false"))
			return 2;
		if (fail && !strcmp(fail, "defaults") &&
		    !strcmp(argv[1], "write"))
			return 1;
		puts("1");
		return 0;
	}
	if (!strcmp(name, "luajit")) {
		CHECK(argc >= 3);
		name = strrchr(argv[1], '/');
		CHECK(name);
		name++;
		if (!strcmp(name, "runtime")) {
			CHECK(argc >= 5);
			if (!strcmp(argv[4], "app")) {
				puts("fixture-owner");
				return 0;
			}
			if (!strcmp(argv[4], "pid") ||
			    !strcmp(argv[4], "launched")) {
				puts("12345");
				return 0;
			}
			if (!strcmp(argv[4], "load")) {
				CHECK(getenv("MAK4_RELAUNCH"));
				return 0;
			}
			CHECK(!strcmp(argv[4], "run"));
			CHECK(argc >= 8);
			if (!strcmp(argv[5], "dock-background") &&
			    !strcmp(argv[7], "fade-off")) {
				puts("ERROR: absent fade runtime");
				return 1;
			}
			if (fail && !strcmp(fail, "icons") &&
			    !strncmp(argv[5], "menubar-icons-", 14)) {
				fputs("ERROR: fixture icon failure\n", stderr);
				return 1;
			}
			puts("PASS: fixture runtime");
			return 0;
		}
		if (!strcmp(name, "panel-process")) {
			if (!strcmp(argv[2], "legacy"))
				return 0;
			CHECK(argc >= 4);
			if (!strcmp(argv[2], "alive"))
				return file_exists(argv[3]) ? 0 : 1;
			if (!strcmp(argv[2], "stop")) {
				unlink(argv[3]);
				return 0;
			}
			CHECK(!strcmp(argv[2], "spawn"));
			CHECK(write_text(argv[3], "12345 fixture\n") == 0);
			return 0;
		}
		CHECK(!strcmp(name, "status-owners"));
		if (fail && !strcmp(fail, "status"))
			return 1;
		puts("PASS: fixture status owners");
		return 0;
	}
	if (!strcmp(name, "panel-items")) {
		CHECK(argc >= 2);
		if (!strcmp(argv[1], "reserve"))
			puts("48");
		else if (!strcmp(argv[1], "displays"))
			puts("1");
		else if (!strcmp(argv[1], "blur"))
			puts("0 100 1");
		return 0;
	}
	puts("PASS: fixture native tool");
	return 0;
}

static void
link_fixture(const char *binary, const char *path)
{
	char *copy = copy_string(path);

	mkdir_p(dirname(copy));
	free(copy);
	CHECK(symlink(binary, path) == 0);
}

int
main(int argc, char **argv)
{
	char tmp[] = "/private/tmp/mak4-lifecycle.XXXXXX";
	char binary[PATH_MAX];
	const char *tools[] = {"bin/luajit", "bin/defaults",
	    "build/mak4-root", "build/menubar-bar", "build/menubar-status",
	    "build/panel-items", "build/dock-call", "build/window-buttons",
	    "src/menubar/inject.sh"};
	char *path, *trace, *text, *backup, *features;
	char *on[] = {"on"}, *off[] = {"off"};
	size_t i;
	pid_t child;

	if (getenv("MAK4_FIXTURE_TRACE"))
		return fixture(argc, argv);
	setvbuf(stdout, NULL, _IOLBF, 0);
	argv0 = "mak4-lifecycle-test";
	CHECK(realpath(argv[0], binary));
	CHECK(mkdtemp(tmp));
	path = copy_string(binary);
	features = pathf("%s/mak4-report", dirname(path));
	free(path);
	path = pathf("%s/job", tmp);
	CHECK(write_text(path, "5 apps checked, 0 unavailable.\n"
	    "ERROR: actual restoration failure\n") == 0);
	free(path);
	path = pathf("%s/job.rc", tmp);
	CHECK(write_text(path, "1\n") == 0);
	free(path);
	CHECK(capture3((char *[]){features, "row", tmp, "Panel", "job",
	    NULL}, 0, 0, &text) == 1);
	CHECK(strstr(text, "actual restoration failure"));
	CHECK(!strstr(text, "0 unavailable"));
	free(text);
	free(features);
	root = tmp;
	dock_state = pathf("%s/state", tmp);
	panel_state = pathf("%s/panel", dock_state);
	settings = pathf("%s/settings", tmp);
	panel_config = pathf("%s/panel.json", settings);
	trace = pathf("%s/trace", tmp);
	CHECK(setenv("MAK4_FIXTURE_TRACE", trace, 1) == 0);
	CHECK(setenv("MAK4_BUILT", "1", 1) == 0);
	path = pathf("%s/bin:/usr/bin:/bin:/usr/sbin:/sbin", tmp);
	CHECK(setenv("PATH", path, 1) == 0);
	free(path);
	for (i = 0; i < LEN(tools); i++) {
		path = pathf("%s/%s", tmp, tools[i]);
		link_fixture(binary, path);
		free(path);
	}
	path = pathf("%s/assets/oxygen-tray", tmp);
	mkdir_p(path);
	free(path);
	path = pathf("%s/menubar-icons", dock_state);
	mkdir_p(path);
	free(path);

	CHECK(panel_cmd(1, on) == 0);
	CHECK(panel_alive("host") == 0);
	CHECK(panel_alive("menus") == 0);
	CHECK(panel_cmd(1, off) == 0);
	CHECK(panel_alive("host") != 0);
	CHECK(panel_alive("menus") != 0);
	CHECK(!is_on("panel"));
	CHECK(panel_cmd(1, off) == 0);
	features = finder_features_on();
	CHECK(has_word(features, "folderpreview"));
	free(features);
	CHECK(dock_load("force", 1, (char *[]){"finder-preview"}) == 0);
	CHECK(getenv("MAK4_RELAUNCH") == NULL);
	CHECK(setenv("MAK4_FIXTURE_FAIL", "icons", 1) == 0);
	child = fork_checked();
	if (!child)
		_exit(panel_cmd(1, on));
	CHECK(wait_status(child) != 0);
	CHECK(panel_alive("host") != 0);
	CHECK(panel_alive("menus") != 0);
	CHECK(is_on("panel"));
	unsetenv("MAK4_FIXTURE_FAIL");
	CHECK(panel_cmd(1, off) == 0);
	CHECK(!is_on("panel"));

	path = pathf("%s/backups/finder-tweaks", tmp);
	mkdir_p(path);
	free(path);
	backup = pathf("%s/backups/finder-tweaks/previous", tmp);
	CHECK(write_text(backup, "domain\tAbsent\t-bool\t<unset>\n"
	    "domain\tEmpty\t-string\t\n"
	    "domain\tEnabled\t-bool\t1\n"
	    "domain\tExisting\t-bool\t0\n") == 0);
	CHECK(finder_tweaks("off") == 0);
	CHECK(!file_exists(backup));
	text = read_text(trace);
	CHECK(text);
	CHECK(!strstr(text, "defaults\tdelete\tdomain\tAbsent"));
	CHECK(strstr(text, "defaults\twrite\tdomain\tEmpty\t-string\t\n"));
	CHECK(strstr(text,
	    "defaults\twrite\tdomain\tExisting\t-bool\tfalse\n"));
	CHECK(strstr(text,
	    "defaults\twrite\tdomain\tEnabled\t-bool\ttrue\n"));
	free(text);

	CHECK(write_text(backup, "domain\tExisting\t-bool\t0\n") == 0);
	CHECK(setenv("MAK4_FIXTURE_FAIL", "defaults", 1) == 0);
	child = fork_checked();
	if (!child)
		_exit(finder_tweaks("off"));
	CHECK(wait_status(child) != 0);
	CHECK(file_exists(backup));
	CHECK(setenv("MAK4_FIXTURE_FAIL", "outputs-restore", 1) == 0);
	CHECK(panel_cmd(1, off) != 0);
	CHECK(is_on("panel"));
	unsetenv("MAK4_FIXTURE_FAIL");
	CHECK(panel_cmd(1, off) == 0);
	CHECK(!is_on("panel"));
	unsetenv("MAK4_FIXTURE_TRACE");
	remove_tree(tmp);
	free(backup);
	free(trace);
	puts("PASS: panel cycles, runtime arguments and Finder restoration");
	return 0;
}
