/* Arranca OzRo en Linux. Si falta el prefix, corre setup.sh primero.
 * La resolución se cambia con ./setup.sh
 * Compilar: make -C linux
 * El binario queda en patch/OzRo (sin extensión).
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static void die(const char *msg)
{
	fprintf(stderr, "Error: %s\n", msg);
	exit(1);
}

static int file_exists(const char *path)
{
	struct stat st;
	return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static int is_executable(const char *path)
{
	return access(path, X_OK) == 0;
}

static int have_cmd(const char *name)
{
	const char *path = getenv("PATH");
	char buf[PATH_MAX];
	const char *start;

	if (path == NULL || path[0] == '\0')
		path = "/usr/bin:/bin";

	for (start = path; *start != '\0';) {
		const char *end = strchr(start, ':');
		size_t len = end ? (size_t)(end - start) : strlen(start);

		if (len == 0) {
			if (snprintf(buf, sizeof buf, "./%s", name) < (int)sizeof buf &&
			    access(buf, X_OK) == 0)
				return 1;
		} else if (len + 1 + strlen(name) + 1 <= sizeof buf) {
			memcpy(buf, start, len);
			buf[len] = '/';
			strcpy(buf + len + 1, name);
			if (access(buf, X_OK) == 0)
				return 1;
		}

		if (end == NULL)
			break;
		start = end + 1;
	}
	return 0;
}

static void client_dir_from_exe(char *out, size_t out_len)
{
	char exe[PATH_MAX];
	ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 1);
	char *slash;

	if (n < 0)
		die("no se pudo resolver la ruta del lanzador");
	exe[n] = '\0';

	slash = strrchr(exe, '/');
	if (slash == NULL)
		die("ruta del lanzador inválida");
	*slash = '\0';

	if (strlen(exe) + 1 > out_len)
		die("ruta del cliente demasiado larga");
	memcpy(out, exe, strlen(exe) + 1);
}

static void prefix_path(char *out, size_t out_len)
{
	const char *override = getenv("OZRO_WINEPREFIX");
	const char *xdg;
	const char *home;
	int n;

	if (override != NULL && override[0] != '\0') {
		if (strlen(override) + 1 > out_len)
			die("OZRO_WINEPREFIX demasiado largo");
		memcpy(out, override, strlen(override) + 1);
		return;
	}

	xdg = getenv("XDG_DATA_HOME");
	home = getenv("HOME");
	if (xdg != NULL && xdg[0] != '\0')
		n = snprintf(out, out_len, "%s/ozro/wine", xdg);
	else if (home != NULL && home[0] != '\0')
		n = snprintf(out, out_len, "%s/.local/share/ozro/wine", home);
	else
		die("falta HOME");

	if (n < 0 || (size_t)n >= out_len)
		die("ruta del prefix demasiado larga");
}

static void parent_dir(const char *path, char *out, size_t out_len)
{
	const char *slash = strrchr(path, '/');
	size_t len;

	if (slash == NULL || slash == path)
		die("ruta del prefix inválida");
	len = (size_t)(slash - path);
	if (len + 1 > out_len)
		die("ruta del prefix demasiado larga");
	memcpy(out, path, len);
	out[len] = '\0';
}

static void run_setup(const char *setup)
{
	pid_t pid = fork();
	int status;

	if (pid < 0)
		die("no se pudo ejecutar setup.sh");
	if (pid == 0) {
		execl(setup, "setup.sh", (char *)NULL);
		_exit(127);
	}
	if (waitpid(pid, &status, 0) < 0)
		die("setup.sh se interrumpió");
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
		die("setup.sh falló");
}

static void launch_game(const char *client_dir, const char *log_path, int argc, char **argv)
{
	pid_t pid = fork();
	char **wargv;
	int i;
	int logfd;
	int nullfd;

	if (pid < 0)
		die("no se pudo lanzar el juego");
	if (pid > 0)
		return;

	if (setsid() < 0)
		_exit(1);

	nullfd = open("/dev/null", O_RDONLY);
	logfd = open(log_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (nullfd >= 0) {
		dup2(nullfd, STDIN_FILENO);
		close(nullfd);
	}
	if (logfd >= 0) {
		dup2(logfd, STDOUT_FILENO);
		dup2(logfd, STDERR_FILENO);
		close(logfd);
	}

	if (chdir(client_dir) != 0)
		_exit(1);

	wargv = calloc((size_t)argc + 2, sizeof *wargv);
	if (wargv == NULL)
		_exit(1);
	wargv[0] = "wine";
	wargv[1] = "OzRo.exe";
	for (i = 1; i < argc; i++)
		wargv[i + 1] = argv[i];
	wargv[argc + 1] = NULL;

	execvp("wine", wargv);
	_exit(127);
}

int main(int argc, char **argv)
{
	char client_dir[PATH_MAX];
	char prefix[PATH_MAX];
	char data_dir[PATH_MAX];
	char setup[PATH_MAX];
	char exe[PATH_MAX];
	char stamp[PATH_MAX];
	char system_reg[PATH_MAX];
	char log_path[PATH_MAX];
	const char *winedebug;

	client_dir_from_exe(client_dir, sizeof client_dir);
	prefix_path(prefix, sizeof prefix);
	parent_dir(prefix, data_dir, sizeof data_dir);

	if (snprintf(setup, sizeof setup, "%s/setup.sh", client_dir) >= (int)sizeof setup ||
	    snprintf(exe, sizeof exe, "%s/OzRo.exe", client_dir) >= (int)sizeof exe ||
	    snprintf(stamp, sizeof stamp, "%s/.ozro-setup-done", prefix) >= (int)sizeof stamp ||
	    snprintf(system_reg, sizeof system_reg, "%s/system.reg", prefix) >= (int)sizeof system_reg ||
	    snprintf(log_path, sizeof log_path, "%s/ozro.log", data_dir) >= (int)sizeof log_path)
		die("ruta demasiado larga");

	if (!is_executable(setup))
		die("falta setup.sh junto a OzRo");
	if (!file_exists(exe))
		die("falta OzRo.exe junto a OzRo");

	if (!file_exists(stamp) || !file_exists(system_reg))
		run_setup(setup);

	if (!have_cmd("wine"))
		die("no está wine en el PATH. Corré ./setup.sh");

	if (setenv("WINEPREFIX", prefix, 1) != 0)
		die("no se pudo definir WINEPREFIX");
	winedebug = getenv("WINEDEBUG");
	if (winedebug == NULL || winedebug[0] == '\0') {
		if (setenv("WINEDEBUG", "-all", 1) != 0)
			die("no se pudo definir WINEDEBUG");
	}
	if (setenv("WINEDLLOVERRIDES", "ddraw,d3dimm,d3d8,d3d9=b;mscoree,mshtml=", 1) != 0)
		die("no se pudo definir WINEDLLOVERRIDES");

	launch_game(client_dir, log_path, argc, argv);
	return 0;
}
