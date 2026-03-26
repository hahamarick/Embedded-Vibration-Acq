#ifdef WIN32

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

SERVICE_STATUS_HANDLE service_handle = 0;
static SERVICE_STATUS service_status;

extern int run;
int main(int argc, char *argv[]);


/* Service control callback */
void __stdcall service_handler(DWORD fdwControl)
{
	switch (fdwControl){
	case SERVICE_CONTROL_CONTINUE:
		/* Continue from Paused state. */
		break;
	case SERVICE_CONTROL_PAUSE:
		/* Pause service. */
		break;
	case SERVICE_CONTROL_SHUTDOWN:
		/* System is shutting down. */
	case SERVICE_CONTROL_STOP:
		/* Service should stop. */
		service_status.dwCurrentState = SERVICE_STOP_PENDING;
		SetServiceStatus(service_handle, &service_status);
		run = 0;
		break;
	}
}


void __stdcall service_main(DWORD dwArgc, LPTSTR *lpszArgv)
{
	char **argv;
	int argc = 1;
	//char conf_path[MAX_PATH + 20];
	//int rc;

	service_handle = RegisterServiceCtrlHandler("vibration", service_handler);
	if (service_handle){

		/*rc = GetEnvironmentVariable("MOSQUITTO_DIR", conf_path, MAX_PATH);
		if (!rc || rc == MAX_PATH){
		service_status.dwCurrentState = SERVICE_STOPPED;
		SetServiceStatus(service_handle, &service_status);
		return;
		}
		strcat(conf_path, "/mosquitto.conf");*/

		argv = malloc(sizeof(char *));
		argv[0] = "vibration";
		argc = 1;

		service_status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
		service_status.dwCurrentState = SERVICE_RUNNING;
		service_status.dwControlsAccepted = SERVICE_ACCEPT_SHUTDOWN | SERVICE_ACCEPT_STOP;
		service_status.dwWin32ExitCode = NO_ERROR;
		service_status.dwCheckPoint = 0;
		SetServiceStatus(service_handle, &service_status);


		TCHAR fullPath[MAX_PATH];
		TCHAR driveLetter[3];
		TCHAR directory[MAX_PATH];
		TCHAR FinalPath[MAX_PATH];
		GetModuleFileName(NULL, fullPath, MAX_PATH);
		_splitpath(fullPath, driveLetter, directory, NULL, NULL);
		sprintf(FinalPath, "%s%s", driveLetter, directory);

		// SetCurrentDirectory("C:\\Users\\A00288\\Documents\\Visual Studio 2013\\Projects\\mqttAgent\\bin\\Release");
		SetCurrentDirectory(FinalPath);


		main(argc, argv);
		free(argv);

		service_status.dwCurrentState = SERVICE_STOPPED;
		SetServiceStatus(service_handle, &service_status);
	}

}


void service_run(void)
{

	SERVICE_TABLE_ENTRY ste[] = {
		{ "vibration", service_main },
		{ NULL, NULL }
	};

	StartServiceCtrlDispatcher(ste);

}

void service_install(void)
{
	SC_HANDLE sc_manager, svc_handle;
	char exe_path[MAX_PATH + 5];
	SERVICE_DESCRIPTION svc_desc;

	GetModuleFileName(NULL, exe_path, MAX_PATH);
	strcat(exe_path, " run");

	sc_manager = OpenSCManager(NULL, NULL, SC_MANAGER_CREATE_SERVICE);
	if (sc_manager){
		svc_handle = CreateService(sc_manager, "vibration", "Vibration Agent",
			SERVICE_START | SERVICE_STOP | SERVICE_CHANGE_CONFIG,
			SERVICE_WIN32_OWN_PROCESS, SERVICE_AUTO_START, SERVICE_ERROR_NORMAL,
			exe_path, NULL, NULL, NULL, NULL, NULL);

		if (svc_handle){
			svc_desc.lpDescription = "Vibration Agent v1.0";
			ChangeServiceConfig2(svc_handle, SERVICE_CONFIG_DESCRIPTION, &svc_desc);
			CloseServiceHandle(svc_handle);
		}
		CloseServiceHandle(sc_manager);
	}
}

void service_uninstall(void)
{
	SC_HANDLE sc_manager, svc_handle;
	SERVICE_STATUS status;

	sc_manager = OpenSCManager(NULL, SERVICES_ACTIVE_DATABASE, SC_MANAGER_CONNECT);
	if (sc_manager){
		svc_handle = OpenService(sc_manager, "vibration", SERVICE_QUERY_STATUS | DELETE);
		if (svc_handle){
			if (QueryServiceStatus(svc_handle, &status)){
				if (status.dwCurrentState == SERVICE_STOPPED){
					DeleteService(svc_handle);
				}
			}
			CloseServiceHandle(svc_handle);
		}
		CloseServiceHandle(sc_manager);
	}
}

#endif