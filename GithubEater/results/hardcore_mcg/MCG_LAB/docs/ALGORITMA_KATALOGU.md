# ALGORİTMA KATALOĞU (MCG_LAB → multiclient_guard/DEV) — 178.3K repo, 2.1G satır canlı analizden üretildi

> HARDCORE_EAT (gh_hardcore.py, MOD-14) çıktısı · kaynak: REPO_COLLECTION_AI/multiclient_guard MD koleksiyonu · tema: multiclient engelleyici / anticheat / VM tespiti / anti-debug / HWID / bypass


## 1. Yöntem dağılımı (hangi teknik kaç repoda görüldü)

| teknik | vuruş | repo | repo % |
|---|---|---|---|
| driver_anticheat | 409.2K | 19.4K | 10.9% |
| mutex_bypass | 262.2K | 19.3K | 10.8% |
| crc_integrity | 685.6K | 15.7K | 8.8% |
| vm_timing | 93.1K | 12.0K | 6.7% |
| injection | 210.6K | 10.9K | 6.1% |
| ad_closehandle | 80.4K | 10.1K | 5.6% |
| ad_int3 | 1.2M | 9.5K | 5.3% |
| mem_write | 78.1K | 8.5K | 4.7% |
| hwid_composite | 233.3K | 8.2K | 4.6% |
| mutex_singleton | 45.1K | 8.1K | 4.5% |
| vm_detect_misc | 174.4K | 7.8K | 4.3% |
| emulation | 83.4K | 7.7K | 4.3% |
| obfuscation | 123.6K | 7.7K | 4.3% |
| wnd_class | 79.6K | 7.1K | 4.0% |
| ad_proc_enum | 48.3K | 6.4K | 3.6% |
| pe_parse | 86.2K | 5.2K | 2.9% |
| vm_cpuid_leaf | 17.8K | 4.2K | 2.3% |
| ad_parent | 38.4K | 4.0K | 2.2% |
| hook_inline | 103.7K | 4.0K | 2.2% |
| ad_dr_regs | 21.8K | 3.1K | 1.8% |
| session_terminal | 41.0K | 3.0K | 1.7% |
| named_event | 13.4K | 2.7K | 1.5% |
| unhooking | 18.2K | 2.7K | 1.5% |
| disk_serial | 16.3K | 2.4K | 1.4% |
| cpu_id | 126.8K | 2.4K | 1.3% |
| trap_flag | 18.8K | 2.0K | 1.1% |
| ad_isdebugger | 11.1K | 2.0K | 1.1% |
| se_debug | 10.1K | 1.9K | 1.1% |
| mac_address | 18.3K | 1.8K | 1.0% |
| ad_dbg_names | 33.2K | 1.6K | 0.9% |
| file_lock | 6.6K | 1.5K | 0.9% |
| ad_output_debug | 33.3K | 1.5K | 0.8% |
| iat_patch | 18.8K | 1.4K | 0.8% |
| ad_peb | 7.5K | 1.4K | 0.8% |
| ad_tls_cb | 18.4K | 1.4K | 0.8% |
| vm_backdoor | 7.2K | 1.3K | 0.7% |
| ad_ntqip | 10.8K | 1.1K | 0.6% |
| kernel_api | 13.2K | 1.1K | 0.6% |
| ad_veh_seh | 3.3K | 1.1K | 0.6% |
| sharedmem_lock | 7.5K | 1.0K | 0.6% |
| vm_sidt | 3.9K | 906 | 0.5% |
| smbios_board | 3.8K | 664 | 0.4% |
| ad_hide_thread | 5.4K | 662 | 0.4% |
| anti_disasm | 1.1K | 589 | 0.3% |
| vm_wmi | 2.0K | 537 | 0.3% |
| machine_guid | 2.9K | 462 | 0.3% |
| job_object | 1.5K | 379 | 0.2% |
| vm_registry | 1.3K | 334 | 0.2% |
| lfh_kuser | 6.2K | 331 | 0.2% |
| handle_protect | 923 | 325 | 0.2% |
| vm_process | 814 | 216 | 0.1% |
| vm_mac_oui | 1.0K | 173 | 0.1% |
| anti_dump | 1.1K | 156 | 0.1% |
| vm_cpuid_vendor | 683 | 123 | 0.1% |
| wine_vpc | 336 | 118 | 0.1% |
| hook_hotpatch | 355 | 102 | 0.1% |
| vm_pci | 65 | 31 | 0.0% |

## 2. Bağımlılık sıralaması (kütüphane ekosistemi)

`numpy`, `react`, `react-dom`, `@types/react`, `@types/node`, `requests`, `@types/react-dom`, `typescript`, `eslint`, `dotenv`, `express`, `axios`, `pandas`, `@vitejs/plugin-react`, `@vitejs`, `vite`, `matplotlib`, `cv2`, `tailwindcss`, `pil`, `flask`, `autoprefixer`, `react-router-dom`, `@testing-library/react`, `@testing-library/jest-dom`


## 3. En yüksek puanlı 25 repo (kendi projemize katacak kaynaklar)

| # | repo | puan | satır | teknikler |
|---|---|---|---|---|
| 1 | sank20144/mns-system | 2039.5 | 31.3K | ad_hide_thread,ad_ntqip,ad_output_debug,ad_closehandle,vm_detect_misc |
| 2 | roadmvn/c-full-offensive-course | 1527.0 | 105.8K | ad_closehandle,mem_write,pe_parse,injection,ad_proc_enum |
| 3 | ayoubfaouzi/al-khaser | 1419.5 | 12.7K | disk_serial,injection,ad_hide_thread,ad_ntqip,ad_closehandle |
| 4 | fengjixuchui/khaleesi | 1357.5 | 12.3K | ad_output_debug,mem_write,ad_hide_thread,ad_ntqip,injection |
| 5 | emtee40/sagaan-anticheat-v2 | 1270.5 | 49.2K | obfuscation,pe_parse,injection,mem_write,kernel_api |
| 6 | explife0011/sagaan-anticheat-v2.0 | 1270.5 | 49.2K | obfuscation,pe_parse,injection,mem_write,kernel_api |
| 7 | eobanz/anti-cheat_bachelor | 1267.0 | 10.2K | injection,vm_timing,mem_write,ad_proc_enum,ad_closehandle |
| 8 | tkazer/scyllahide-for-ida9.0rc | 1193.0 | 212.4K | vm_timing,mem_write,ad_output_debug,ad_peb,ad_ntqip |
| 9 | yunsjxh/dzjs-trainer | 1189.0 | 197.6K | ad_closehandle,injection,vm_timing,pe_parse,hook_inline |
| 10 | lovuwer/fluffyapp-re | 1174.0 | 79.8K | crc_integrity,obfuscation,pe_parse,vm_timing,ad_ntqip |
| 11 | lambda-ware/source-leaks | 1171.0 | 31.6K | pe_parse,ad_ntqip,ad_parent,ad_closehandle,crc_integrity |
| 12 | x64dbg/scyllahide | 1143.0 | 47.1K | vm_timing,mem_write,ad_output_debug,ad_peb,ad_ntqip |
| 13 | zac-sec/zac | 1142.5 | 64.9K | hwid_composite,ad_closehandle,pe_parse,ad_dr_regs,iat_patch |
| 14 | 0xjs/redteaming_cheatsheet | 1141.0 | 149.6K | hook_inline,ad_closehandle,ad_proc_enum,injection,pe_parse |
| 15 | fa1c0n35/redteaming_cheatsheet | 1141.0 | 149.5K | hook_inline,ad_closehandle,ad_proc_enum,injection,pe_parse |
| 16 | narweex/zyko-cheats | 1072.5 | 331.9K | injection,vm_timing,mem_write,ad_output_debug,ad_proc_enum |
| 17 | not1cyyy/powervm | 1063.5 | 96.2K | ad_output_debug,cpu_id,hook_inline,mac_address,kernel_api |
| 18 | hsheric0210/antidebug.net | 1060.5 | 8.6K | ad_ntqip,mem_write,ad_output_debug,ad_closehandle,ad_parent |
| 19 | unknownv2/corehook.hooking | 1040.5 | 77.0K | hook_inline,wnd_class,ad_closehandle,injection,pe_parse |
| 20 | pickbowen/opennilore | 1034.5 | 67.2K | hwid_composite,mutex_bypass,ad_closehandle,disk_serial,driver_anticheat |
| 21 | no33l/vgk-platform-security | 1027.0 | 54.9K | hwid_composite,driver_anticheat,cpu_id,obfuscation,crc_integrity |
| 22 | apriorit/apihookinglibraries | 1024.0 | 401.5K | hook_inline,pe_parse,wnd_class,ad_closehandle,injection |
| 23 | rngesussolutions/checkmate | 1023.5 | 53.7K | driver_anticheat,crc_integrity,pe_parse,ad_closehandle,ad_parent |
| 24 | moserd3/hook-injector | 1022.5 | 96.3K | hook_inline,pe_parse,wnd_class,ad_closehandle,injection |
| 25 | microsoft/detours | 1019.5 | 95.5K | hook_inline,pe_parse,wnd_class,ad_closehandle,injection |

## 4. Hasat edilmiş algoritma parçaları (en iyi gerçek kodlar)


### MULTICLIENT

**`Block`** — ayoubfaouzi/al-khaser (puan 1419.5):

```cpp
	Checks if the BeingDebugged flag is set in the Process Environment Block (PEB).
	This is effectively the same code that IsDebuggerPresent() executes internally.
	The PEB pointer is fetched from DWORD FS:[0x30] on x86_32 and QWORD GS:[0x60] on x86_64.

Arguments:

	None

Return Value:

	TRUE - if debugger was detected
	FALSE - otherwise
--*/
{
#if defined (ENV64BIT)
	PPEB pPeb = (PPEB)__readgsqword(0x60);

#elif defined(ENV32BIT)
	PPEB pPeb = (PPEB)__readfsdword(0x30);

#endif

	return pPeb->BeingDebugged == 1;
}
```

**`Block`** — ayoubfaouzi/al-khaser (puan 1419.5):

```cpp
	fetched via the WoW64 Thread Environment Block (TEB) at FS:[0x18]-0x2000.

Arguments:

	None

Return Value:

	TRUE - if debugger was detected
	FALSE - otherwise
--*/
{
	PDWORD pNtGlobalFlag = NULL, pNtGlobalFlagWoW64 = NULL;

#if defined (ENV64BIT)
	pNtGlobalFlag = (PDWORD)(__readgsqword(0x60) + 0xBC);

#elif defined(ENV32BIT)
	/* NtGlobalFlags for real 32-bits OS */
	BYTE* _teb32 = (BYTE*)__readfsdword(0x18);
	DWORD _peb32 = *(DWORD*)(_teb32 + 0x30);
	pNtGlobalFlag = (PDWORD)(_peb32 + 0x68);

	if (IsWoW64())
	{
		/* In Wow64, there is a separate PEB for the 32-bit portion and the 64-bit portion
		which we can double-check */
		
		BYTE* _teb64 = (BYTE*)__readfsdword(0x18) - 0x2000;
		DWORD6
```

**`Catch_I_RpcRequestMutex`** — apriorit/apihookinglibraries (puan 1024.0):

```cpp
static void RPC_ENTRY Catch_I_RpcRequestMutex(I_RPC_MUTEX * Mutex)
{
    CRouteTime rt(E_I_RpcRequestMutex);
    Real_I_RpcRequestMutex(Mutex);
}

static void RPC_ENTRY Catch_I_RpcClearMutex(I_RPC_MUTEX Mutex)
{
    CRouteTime rt(E_I_RpcClearMutex);
    Real_I_RpcClearMutex(Mutex);
}

static void * RPC_ENTRY Catch_I_RpcAllocate(unsigned int Size)
{
    CRouteTime rt(E_I_RpcAllocate);
    return Real_I_RpcAllocate(Size);
}

static void RPC_ENTRY Catch_I_RpcFree(void * Object)
{
    CRouteTime rt(E_I_RpcFree);
    Real_I_RpcFree(Object);
}

static void RPC_ENTRY Catch_I_RpcPauseExecution(unsigned long Milliseconds)
{
    CRouteTime rt(E_I_RpcPauseExecution);
    Real_I_RpcPauseExecution(Millis
```

**`Catch_I_RpcClearMutex`** — apriorit/apihookinglibraries (puan 1024.0):

```cpp
static void RPC_ENTRY Catch_I_RpcClearMutex(I_RPC_MUTEX Mutex)
{
    CRouteTime rt(E_I_RpcClearMutex);
    Real_I_RpcClearMutex(Mutex);
}

static void * RPC_ENTRY Catch_I_RpcAllocate(unsigned int Size)
{
    CRouteTime rt(E_I_RpcAllocate);
    return Real_I_RpcAllocate(Size);
}

static void RPC_ENTRY Catch_I_RpcFree(void * Object)
{
    CRouteTime rt(E_I_RpcFree);
    Real_I_RpcFree(Object);
}

static void RPC_ENTRY Catch_I_RpcPauseExecution(unsigned long Milliseconds)
{
    CRouteTime rt(E_I_RpcPauseExecution);
    Real_I_RpcPauseExecution(Milliseconds);
}

#if _MSC_VER < 1300
static RPC_STATUS RPC_ENTRY Catch_I_RpcMonitorAssociation(RPC_BINDING_HANDLE Handle,
                              
```


### VM_DETECT

**`SandboxClient`** — arasuaswin/cloudcrucible (puan 980.5):

```js
function SandboxClient() {
    const [activeTab, setActiveTab] = useState<TabId>('replay')

    return (
        <div>
            {/* Breadcrumb */}
            <div style={{ marginBottom: '16px' }}>
                <span style={{ fontSize: '0.8125rem', color: 'var(--text-muted)' }}>
                    <a href="/samples" style={{ color: 'var(--text-muted)' }}>Samples</a>
                    {' / '}
                    <a href="/reports" style={{ color: 'var(--text-muted)' }}>Reports</a>
                    {' / '}
                    <span style={{ color: 'var(--text-primary)', fontWeight: 500 }}>Sandbox Analysis</span>
                </span>
            </div>

            {/* Sample Hea
```

**`SandboxPage`** — arasuaswin/cloudcrucible (puan 980.5):

```js
function SandboxPage() {
    return (
        <Suspense fallback={<div>Loading Sandbox...</div>}>
            <SandboxClient />
        </Suspense>
    )
}
```

**`SandboxReplay`** — arasuaswin/cloudcrucible (puan 980.5):

```js
function SandboxReplay({ events }: { events?: SandboxEvent[] }) {
    const allEvents = events || demoEvents
    const [playing, setPlaying] = useState(false)
    const [speed, setSpeed] = useState(1)
    const [currentIdx, setCurrentIdx] = useState(0)
    const [filterType, setFilterType] = useState<string>('all')
    const timerRef = useRef<NodeJS.Timeout | null>(null)
    const logRef = useRef<HTMLDivElement>(null)

    const visibleEvents = allEvents.slice(0, currentIdx + 1)
    const filtered = filterType === 'all' ? visibleEvents : visibleEvents.filter(e => e.type === filterType)

    const play = useCallback(() => {
        if (currentIdx >= allEvents.length - 1) {
            setCurr
```

**`ensure_sandbox_running`** — arasuaswin/cloudcrucible (puan 980.5):

```py
def ensure_sandbox_running():
    """
    Check if sandbox EC2 is running, start it if stopped.
    """
    try:
        response = ec2.describe_instances(InstanceIds=[SANDBOX_INSTANCE_ID])
        instance_state = response['Reservations'][0]['Instances'][0]['State']['Name']
        
        if instance_state == 'stopped':
            logger.info("Sandbox instance is stopped, starting...")
            ec2.start_instances(InstanceIds=[SANDBOX_INSTANCE_ID])
            
            # Wait for instance to be running (max 2 minutes)
            waiter = ec2.get_waiter('instance_running')
            waiter.wait(
                InstanceIds=[SANDBOX_INSTANCE_ID],
                WaiterConfig={'De
```


### ANTI_DEBUG

**`IsDebuggerPresent`** — ayoubfaouzi/al-khaser (puan 1419.5):

```cpp
	Calls the IsDebuggerPresent() API. This function is part of the
	Win32 Debugging API and it returns TRUE if a user mode debugger
	is present. Internally, it simply returns the value of the
	PEB->BeingDebugged flag.

Arguments:

	None

Return Value:

	TRUE - if debugger was detected
	FALSE - otherwise
--*/
{
	return IsDebuggerPresent();
}
```

**`MemoryBreakpoints_PageGuard`** — ayoubfaouzi/al-khaser (puan 1419.5):

```cpp
BOOL MemoryBreakpoints_PageGuard()
{
	UCHAR *pMem = NULL;
	SYSTEM_INFO SystemInfo = { 0 };
	DWORD OldProtect = 0;
	PVOID pAllocation = NULL; // Get the page size for the system 

	// Retrieves information about the current system.
	GetSystemInfo(&SystemInfo);

	// Allocate memory 
	pAllocation = VirtualAlloc(NULL, SystemInfo.dwPageSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
	if (pAllocation == NULL)
		return FALSE;

	// Write a ret to the buffer (opcode 0xc3)
	RtlFillMemory(pAllocation, 1, 0xC3);

	// Make the page a guard page         
	if (VirtualProtect(pAllocation, SystemInfo.dwPageSize, PAGE_EXECUTE_READWRITE | PAGE_GUARD, &OldProtect) == 0)
		return FALSE;

	__try
	{
		((v
```

**`CBPAUSEDEBUG`** — air14/hyperhide (puan 950.0):

```cpp
PLUG_EXPORT void CBPAUSEDEBUG(CBTYPE cbType, PLUG_CB_PAUSEDEBUG* info) 
{
    if (g_HyperHideDrv->GetDriverHandleValue() != INVALID_HANDLE_VALUE)
        g_HyperHideDrv->CallDriver(IOCTL_PROCESS_STOPPED);
    Paused = TRUE;
}

PLUG_EXPORT void CBRESUMEDEBUG(CBTYPE cbType, PLUG_CB_RESUMEDEBUG* info)
{
    if (g_HyperHideDrv->GetDriverHandleValue() != INVALID_HANDLE_VALUE)
        g_HyperHideDrv->CallDriver(IOCTL_PROCESS_RESUMED);
    Paused = FALSE;
}

void DebugLoop(CBTYPE cbType, void* callbackInfo) 
{
    PLUG_CB_DEBUGEVENT* de = (PLUG_CB_DEBUGEVENT*)callbackInfo;
    DEBUG_EVENT* DebugEvent = de->DebugEvent;

    if (g_Settings->GetCurrentProfile().ClearHeapFlags == TRUE)
    {
        if
```

**`CBRESUMEDEBUG`** — air14/hyperhide (puan 950.0):

```cpp
PLUG_EXPORT void CBRESUMEDEBUG(CBTYPE cbType, PLUG_CB_RESUMEDEBUG* info)
{
    if (g_HyperHideDrv->GetDriverHandleValue() != INVALID_HANDLE_VALUE)
        g_HyperHideDrv->CallDriver(IOCTL_PROCESS_RESUMED);
    Paused = FALSE;
}

void DebugLoop(CBTYPE cbType, void* callbackInfo) 
{
    PLUG_CB_DEBUGEVENT* de = (PLUG_CB_DEBUGEVENT*)callbackInfo;
    DEBUG_EVENT* DebugEvent = de->DebugEvent;

    if (g_Settings->GetCurrentProfile().ClearHeapFlags == TRUE)
    {
        if (PebFix == TRUE)
        {
            g_HyperHideDrv->CallDriver(IOCTL_SET_PEB_DEBUGGER_FLAG);
            PebFix = FALSE;
        }
        
        if (DebugEvent->u.LoadDll.lpBaseOfDll == NtdllModule)
        {
           
```


### HOOK_IAT

**`ModuleBoundsHookCheckSingle`** — ayoubfaouzi/al-khaser (puan 1419.5):

```cpp
bool ModuleBoundsHookCheckSingle(HMODULE dll, char* apiList)
{
	MODULEINFO moduleInfo;
	if (GetModuleInformation(GetCurrentProcess(), dll, &moduleInfo, sizeof(MODULEINFO)) == FALSE)
	{
		// todo: error condition
		return FALSE;
	}

	PVOID moduleBottom = moduleInfo.lpBaseOfDll;
	PVOID moduleTop = reinterpret_cast<PVOID>((reinterpret_cast<unsigned char*>(moduleBottom) + moduleInfo.SizeOfImage));

	char* currentAPI = NULL;
	char* nextAPI = NULL;
	currentAPI = strtok_s(apiList, " ", &nextAPI);

	bool foundHook = false;

	while (currentAPI != NULL)
	{
		PVOID procAddr = GetProcAddress(dll, currentAPI);
		if (procAddr != NULL)
		{
			if (procAddr < moduleBottom || procAddr >= moduleTop)
			{
				f
```

**`ModuleBoundsHookCheck`** — ayoubfaouzi/al-khaser (puan 1419.5):

```cpp
BOOL ModuleBoundsHookCheck()
{
	bool foundHook = ModuleBoundsHookCheckSingle(LoadLibrary(_T("kernel32.dll")), apis_kernel32) &&
		ModuleBoundsHookCheckSingle(LoadLibrary(_T("ntdll.dll")), apis_ntdll) &&
		ModuleBoundsHookCheckSingle(LoadLibrary(_T("user32.dll")), apis_user32);

	return foundHook ? TRUE : FALSE;
}
```

**`Catch_I_RpcMonitorAssociation`** — apriorit/apihookinglibraries (puan 1024.0):

```cpp
static RPC_STATUS RPC_ENTRY Catch_I_RpcMonitorAssociation(RPC_BINDING_HANDLE Handle,
                                                          PRPC_RUNDOWN RundownRoutine,
                                                          void * Context)
{
    CRouteTime rt(E_I_RpcMonitorAssociation);
    return Real_I_RpcMonitorAssociation(Handle, RundownRoutine, Context);
}

static RPC_STATUS RPC_ENTRY Catch_I_RpcStopMonitorAssociation(RPC_BINDING_HANDLE Handle)
{
    CRouteTime rt(E_I_RpcStopMonitorAssociation);
    return Real_I_RpcStopMonitorAssociation(Handle);
}
#endif

static STDMETHODIMP Catch_IPing_Ping(IPing *pip)
{
    HRESULT hr;
    InterlockedIncrement(&s_nInCall);
    {
        CRoute
```

**`Catch_I_RpcStopMonitorAssociation`** — apriorit/apihookinglibraries (puan 1024.0):

```cpp
static RPC_STATUS RPC_ENTRY Catch_I_RpcStopMonitorAssociation(RPC_BINDING_HANDLE Handle)
{
    CRouteTime rt(E_I_RpcStopMonitorAssociation);
    return Real_I_RpcStopMonitorAssociation(Handle);
}
#endif

static STDMETHODIMP Catch_IPing_Ping(IPing *pip)
{
    HRESULT hr;
    InterlockedIncrement(&s_nInCall);
    {
        CRouteTime rt(E_Proxy);
        hr = pip->Ping();
    }
    InterlockedDecrement(&s_nInCall);
    return hr;
}

static STDMETHODIMP Catch_IPing_PingToServer(IPing *pip, LPSTR pszString)
{
    HRESULT hr;
    InterlockedIncrement(&s_nInCall);
    {
        CRouteTime rt(E_Proxy);
        hr = pip->PingToServer(pszString);
    }
    InterlockedDecrement(&s_nInCall);
    return
```


### INJECTION

**`InjectAPC`** — 0xjs/redteaming_cheatsheet (puan 1141.0):

```cpp
int InjectAPC(int pid, HANDLE hProc, unsigned char * payl, unsigned int payl_len) {

	HANDLE hThread = NULL;
	LPVOID pRemoteCode = NULL;
	CONTEXT ctx;

	// find a thread in target process
	hThread = FindThread(pid);
	if (hThread == NULL) {
		printf("Error, hijack unsuccessful.\n");
		return -1;
	}

	// Decrypt and inject payl
	AESDecrypt((char *) payl, payl_len, (char *) key, sizeof(key));	

	// perform payl injection
	pRemoteCode = VirtualAllocEx(hProc, NULL, payl_len, MEM_COMMIT, PAGE_EXECUTE_READ);
	WriteProcessMemory(hProc, pRemoteCode, (PVOID) payl, (SIZE_T) payl_len, (SIZE_T *) NULL);

	// execute the payl by adding async procedure call (APC) object to thread's APC queue
	QueueUserAPC(
```

**`InjectVIEW`** — 0xjs/redteaming_cheatsheet (puan 1141.0):

```cpp
int InjectVIEW(HANDLE hProc, unsigned char * payl, unsigned int payl_len) {

	HANDLE hSection = NULL;
	PVOID pLocalView = NULL, pRemoteView = NULL;
	HANDLE hThread = NULL;
	CLIENT_ID cid;

	// create memory section
	NtCreateSection_t pNtCreateSection = (NtCreateSection_t) GetProcAddress(GetModuleHandle("NTDLL.DLL"), "NtCreateSection");
	if (pNtCreateSection == NULL)
		return -2;
	pNtCreateSection(&hSection, SECTION_ALL_ACCESS, NULL, (PLARGE_INTEGER) &payl_len, PAGE_EXECUTE_READWRITE, SEC_COMMIT, NULL);

	// create local section view
	NtMapViewOfSection_t pNtMapViewOfSection = (NtMapViewOfSection_t) GetProcAddress(GetModuleHandle("NTDLL.DLL"), "NtMapViewOfSection");
	if (pNtMapViewOfSection =
```

**`Inject`** — 0xjs/redteaming_cheatsheet (puan 1141.0):

```cpp
int Inject(HANDLE hProc, unsigned char * payl, unsigned int len) {

        LPVOID pRemoteCode = NULL;
        HANDLE hThread = NULL;
  
        pRemoteCode = VirtualAllocEx(hProc, NULL, len, MEM_COMMIT, PAGE_EXECUTE_READ);
        WriteProcessMemory(hProc, pRemoteCode, (PVOID)payl, (SIZE_T)len, (SIZE_T *)NULL);
        
        hThread = CreateRemoteThread(hProc, NULL, 0, pRemoteCode, NULL, 0, NULL);
        if (hThread != NULL) {
                WaitForSingleObject(hThread, 500);
                CloseHandle(hThread);
                return 0;
        }
        return -1;
}


int main(void) {
    
	int pid = 0;
    HANDLE hProc = NULL;

	pid = FindTarget("notepad.exe");

	if (pid) {
		print
```

**`InjectCTX`** — 0xjs/redteaming_cheatsheet (puan 1141.0):

```cpp
int InjectCTX(int pid, HANDLE hProc, unsigned char * payl, unsigned int payl_len) {

	HANDLE hThread = NULL;
	LPVOID pRemoteCode = NULL;
	CONTEXT ctx;

	// find a thread in target process
	hThread = FindThread(pid);
	if (hThread == NULL) {
		printf("Error, hijack unsuccessful.\n");
		return -1;
	}

	// Decrypt payl
	AESDecrypt((char *) payl, payl_len, (char *) key, sizeof(key));
	
	// perform payl injection
	pRemoteCode = VirtualAllocEx(hProc, NULL, payl_len, MEM_COMMIT, PAGE_EXECUTE_READ);
	WriteProcessMemory(hProc, pRemoteCode, (PVOID) payl, (SIZE_T) payl_len, (SIZE_T *) NULL);

	// execute the payl by hijacking a thread in target process
	SuspendThread(hThread);	
	ctx.ContextFlags = CONTE
```


### HWID

**`_scan_ctl_code_macros`** — c2xorc4/argus (puan 1000.0):

```py
def _scan_ctl_code_macros(text, file_path):
    out = []
    for m in _CTL_CODE_RE.finditer(text):
        dev_raw, fn_raw, meth_raw, acc_raw = (m.group(i) for i in range(1, 5))
        try:
            dev = (_CTL_CODE_DEVICE_VALS.get(dev_raw)
                   if dev_raw.startswith("FILE_") else _parse_ioctl_int(dev_raw))
            if dev is None:
                continue
            fn = _parse_ioctl_int(fn_raw)
            meth = (_CTL_CODE_METHOD_VALS.get(meth_raw)
                    if meth_raw.startswith("METHOD_") else _parse_ioctl_int(meth_raw))
            if meth is None:
                continue
            acc = (_CTL_CODE_ACCESS_VALS.get(acc_raw)
                   if acc_r
```

**`GetPhysicalDriveSerialNumber`** — ap0dexme0/mhp-anticheat (puan 684.5):

```cpp
bool GetPhysicalDriveSerialNumber(int PhysicalDriveNumber,char* PhysicalDriveSerial,int PhysicalDriveSerialSize) // OK
{
	char PhysicalDrivePath[MAX_PATH];

	wsprintf(PhysicalDrivePath,"\\\\.\\PhysicalDrive%d",PhysicalDriveNumber);

	HANDLE PhysicalDriveHandle = CreateFile(PhysicalDrivePath,0,FILE_SHARE_READ | FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0);

	if(PhysicalDriveHandle == INVALID_HANDLE_VALUE)
	{
		return 0;
	}

	DWORD BytesReturned;

	STORAGE_PROPERTY_QUERY StoragePropertyQuery;

	STORAGE_DESCRIPTOR_HEADER StorageDescriptorHeader;

	memset(&StoragePropertyQuery,0,sizeof(StoragePropertyQuery));

	memset(&StorageDescriptorHeader,0,sizeof(StorageDescriptorHeader));

	StoragePropertyQuery.P
```

**`_fingerprints`** — 9ith4b/binary-tracer (puan 545.5):

```py
def _fingerprints(report: dict) -> dict[str, Counter]:
    categories: dict[str, list] = {
        "modules": [{"name": module.get("name"),
                     "is_main": module.get("is_main", False)}
                    for module in report["modules"]],
        "files": report["behaviors"]["files"],
        "registry": report["behaviors"]["registry"],
        "network": report["behaviors"]["network"],
        "environment": report["behaviors"]["environment"],
        "persistence": report["behaviors"]["persistence_candidates"],
        "anti_analysis": [{"technique": finding.get("technique"),
                           "source": finding.get("source"),
                           "result_pha
```

**`secret_fingerprint`** — bvspsite/bypassffanjaymabar (puan 520.5):

```py
def secret_fingerprint(value: str) -> str:
    return hashlib.sha256(value.encode("utf-8")).hexdigest()

def encrypt_payload_with(data_dict: dict, key: bytes) -> dict:
    raw_json = json.dumps(data_dict).encode("utf-8")
    iv_bytes = secrets.token_bytes(16)
    cipher = AES.new(key, AES.MODE_CBC, iv_bytes)
    padded_data = pad(raw_json, 16)
    encrypted_bytes = cipher.encrypt(padded_data)
    combined = iv_bytes + encrypted_bytes
    enc_hex = combined.hex()
    sig_hex = sign_payload_rsa(enc_hex)
    return {
        "encrypted_payload": enc_hex,
        "rsa_signature": sig_hex
    }

def encrypt_payload_aes(data_dict: dict) -> dict:
    return encrypt_payload_with(data_dict, PAYLOAD_A
```


### BYPASS

**`initialize_blackcipher_bypass`** — 67-6f-64/firefly (puan 643.0):

```cpp
	bool initialize_blackcipher_bypass(HMODULE module)
	{
		return (Hook_GetCommandLineW(true) && Hook_CopyFileW(true));
	}
}
```

**`StartBypass`** — bboldaccount/gepardbypass (puan 564.5):

```cpp
void StartBypass() {
	g_addresses.Initialize(WinApi::GetModuleBaseAddress(GetCurrentProcessId(), L"Jogar.exe")); // Jogar.exe = game executable name

	Bypass::Initialize();
	Bypass::PatchFreeConsole();

	if (!Utils::InitializeConsole()) { // No console wtf
		return;
	}

	// auto load this dll by adding as dependency of binkw32
	Bypass::EraseHeaders(GetModuleHandleA("binkw32.dll"));
	Bypass::EraseHeaders(GetModuleHandleA("usern32.dll"));
	Bypass::UnlinkModule(L"binkw32.dll");
	Bypass::UnlinkModule(L"usern32.dll");
	Bypass::Wow64Hook();
	Threading::CreateFakeThread(PatchHooks);

	//Bypass::SetExceptionFilter(NULL); // Not necessary as they handler will not be trigered with our hooks
	//Bypass:
```

**`SafeGodModeBypass`** — batw7/core-private-open-source (puan 558.5):

```cpp
		bool SafeGodModeBypass() {
			ULONGLONG now = GetTickCount64();
			if (now - lastGodModeWrite < 100) {
				return false;
			}
			float cyclePos = GetCyclePosition();
			bool shouldWrite = false;
			if (cyclePos < 0.1f) {
				shouldWrite = true;
				godModeWritePhase = 1;
			}
			else if (cyclePos > 0.1f && cyclePos < 0.4f && godModeWritePhase == 1) {
				shouldWrite = RandomInt(1, 100) <= 70;
				if (shouldWrite) godModeWritePhase = 2;
			}
			else if (cyclePos > 0.85f) {
				godModeWritePhase = 0;
				shouldWrite = false;
			}
			if (shouldWrite) {
				lastGodModeWrite = now;
			}
			return shouldWrite;
		}
		static ULONGLONG lastDamageModWrite = 0;
		bool SafeDamageModBypass() {
			ULONG
```

**`SafeDamageModBypass`** — batw7/core-private-open-source (puan 558.5):

```cpp
		bool SafeDamageModBypass() {
			ULONGLONG now = GetTickCount64();
			if (now - lastDamageModWrite < 150) {
				return false;
			}
			float cyclePos = GetCyclePosition();
			if (cyclePos > 0.88f) {
				return false;
			}
			if (cyclePos < 0.15f) {
				lastDamageModWrite = now;
				return true;
			}
			if (RandomInt(1, 100) <= 30) {
				lastDamageModWrite = now;
				return true;
			}
			return false;
		}
		bool SafeHealthBypass(float currentHealth, float targetHealth) {
			if (targetHealth <= currentHealth) return false;
			float healDelta = targetHealth - currentHealth;
			if (healDelta > 200.0f) return false;
			return true;
		}
		bool SafeArmorBypass(float currentArmor, float targetArmor)
```


### KERNEL

**`_scan_ioctl_switch_cases`** — c2xorc4/argus (puan 1000.0):

```py
def _scan_ioctl_switch_cases(text, file_path):
    out = []
    for m in _IOCTL_SWITCH_RE.finditer(text):
        brace_pos = text.find("{", m.end())
        if brace_pos == -1:
            continue
        depth, i = 1, brace_pos + 1
        while i < len(text) and depth > 0:
            c = text[i]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
            i += 1
        switch_body = text[brace_pos + 1: i - 1]
        body_offset = brace_pos + 1
        for cm in _IOCTL_CASE_RE.finditer(switch_body):
            try:
                code = _parse_ioctl_int(cm.group(1)) & 0xFFFFFFFF
            except Exception:
                con
```

**`_scan_ioctl_bindings`** — c2xorc4/argus (puan 1000.0):

```py
def _scan_ioctl_bindings(text, file_path):
    out = []
    for m in _IOCTL_CMP_RE.finditer(text):
        try:
            code = _parse_ioctl_int(m.group(1)) & 0xFFFFFFFF
        except Exception:
            continue
        line = text[:m.start()].count("\n") + 1
        out.append(IoctlBinding(code=code,
                                matched_text=text[max(0, m.start()-30):m.end()+80].strip(),
                                file=file_path, line=line))
    for m in _IOCTL_DIC_RE.finditer(text):
        try:
            code = _parse_ioctl_int(m.group(1)) & 0xFFFFFFFF
        except Exception:
            continue
        line = text[:m.start()].count("\n") + 1
        out.append(IoctlB
```

**`scan_comment`** — alsch092/ultimateanticheat (puan 945.0):

```cpp
    bool scan_comment()
    {
        switch (get())
        {
            // single-line comments skip input until a newline or EOF is read
            case '/':
            {
                while (true)
                {
                    switch (get())
                    {
                        case '\n':
                        case '\r':
                        case char_traits<char_type>::eof():
                        case '\0':
                            return true;

                        default:
                            break;
                    }
                }
            }

            // multi-line comments skip input until */ is read
            case '*':
    
```

**`proc_mem_snapshot`** — 1phirum/vm-protect-unpack (puan 909.5):

```cpp
int      proc_mem_snapshot(uint32_t pid, uint64_t lo, uint64_t hi,
                           vmpx_mem_region_t** out, size_t* count);
void     proc_mem_free(vmpx_mem_region_t* regions);

/* armor */
int      launch_armored(const wchar_t* exe, int armor, int wait_ms);
int      launch_armored_ex(const wchar_t* exe, int armor, int wait_ms,
                           const wchar_t* window_class);
int      anti_install(void);
int      anti_hook_count(void);
int      anti_hook_fail_count(void);
const char* anti_hook_name(int index);

/* inject */
int      inject_dll(uint32_t pid, const wchar_t* dll);
int      inject_dll_base(uint32_t pid, const wchar_t* dll, uintptr_t* base_out);
int      module_
```


### DIGER

**`_scan_py_poc_bindings`** — c2xorc4/argus (puan 1000.0):

```py
def _scan_py_poc_bindings(text, file_path):
    ioctls, devices = [], []
    for m in _PY_DEVICE_PATH_RE.finditer(text):
        name = m.group(1) or m.group(2) or ""
        if name:
            devices.append(name)
    seen = set()
    for m in _PY_CONST_RE.finditer(text):
        try:
            code = _parse_ioctl_int(m.group(2)) & 0xFFFFFFFF
        except Exception:
            continue
        if not _looks_like_ioctl_constant(code) or code in seen:
            continue
        seen.add(code)
        line = text[:m.start()].count("\n") + 1
        ioctls.append(IoctlBinding(code=code, matched_text=m.group(0).strip(),
                                   file=file_path, line=line))
    
```

**`Protect`** — alsch092/ultimateanticheat (puan 945.0):

```cpp
    void Protect() 
    {
        SIZE_T viewSize = 0;
        LARGE_INTEGER sectionOffset = {};
        NTSTATUS ntstatus = NtUnmapViewOfSection(NtCurrentProcess(), pViewBase); // unmap original view

        ntstatus = NtMapViewOfSection(hSection, NtCurrentProcess(), &pViewBase, 0, 0, &sectionOffset, &viewSize, ViewUnmap, SEC_NO_CHANGE, PAGE_EXECUTE_READ); //map with SEC_NO_CHANGE and use PAGE_EXECUTE_READ
        if (!NT_SUCCESS(ntstatus))
        {
            throw std::runtime_error("Failed to remap view as protected");
        }
    }

    ~ProtectedMemory() // unmap view of section
    {
        if (hSection && hSection != INVALID_HANDLE_VALUE)
        {
            
```

**`scan_string`** — alsch092/ultimateanticheat (puan 945.0):

```cpp
    token_type scan_string()
    {
        // reset token_buffer (ignore opening quote)
        reset();

        // we entered the function by reading an open quote
        JSON_ASSERT(current == '\"');

        while (true)
        {
            // get next character
            switch (get())
            {
                // end of file while parsing string
                case char_traits<char_type>::eof():
                {
                    error_message = "invalid string: missing closing quote";
                    return token_type::parse_error;
                }

                // closing quote
                case '\"':
                {
                    return token_type::va
```

**`scan_literal`** — alsch092/ultimateanticheat (puan 945.0):

```cpp
    token_type scan_literal(const char_type* literal_text, const std::size_t length,
                            token_type return_type)
    {
        JSON_ASSERT(char_traits<char_type>::to_char_type(current) == literal_text[0]);
        for (std::size_t i = 1; i < length; ++i)
        {
            if (JSON_HEDLEY_UNLIKELY(char_traits<char_type>::to_char_type(get()) != literal_text[i]))
            {
                error_message = "invalid literal";
                return token_type::parse_error;
            }
        }
        return return_type;
    }

    /////////////////////
    // input management
    /////////////////////

    /// reset token_buffer; current character is beginning o
```
