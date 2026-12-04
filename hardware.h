#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <batclass.h>
#include <setupapi.h>
#include <initguid.h>
#include <devguid.h>
#include <wbemidl.h>
#include <oleauto.h>
#include <dxgi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <string>
#include <vector>
#include <array>
#include <cstring>
#include <cstdlib>

struct InfoDisco {
    char letra = 0;
    double totalGB = 0.0;
    double livreGB = 0.0;
};

struct DadosDiagnostico {
    std::string nomeComputador = "Desconhecido";
    std::string nomeCPU = "Processador Desconhecido";
    DWORD mhzCPU = 0;
    DWORD nucleosLogicos = 0;
    ULONGLONG uptimeSegundos = 0;
    DWORD usoRamPorcento = 0;
    double ramTotalGB = 0.0;
    double ramLivreGB = 0.0;

    std::string nomeGPU = "Adaptador Grafico Padrao";
    double vramGpuMB = 0.0;
    double usoCpuPorcento = 0.0;
    double usoGpuPorcento = 0.0;

    std::vector<InfoDisco> discos;

    std::string biosFabricante = "N/A";
    std::string biosVersao = "N/A";
    std::string biosData = "N/A";
    std::string placaFabricante = "N/A";
    std::string placaProduto = "N/A";
    std::string placaSerial = "N/A";

    bool temBateria = false;
    bool carregando = false;
    int cargaPorcento = 0;
    ULONG capFabricaMWh = 0;
    ULONG capAtualMWh = 0;
    double desgastePorcento = 0.0;

    bool smartDisponivel = false;
    bool smartFalhaPrevista = false;
    std::string statusSmart = "Execute como Administrador para ler";

    bool tempDisponivel = false;
    double tempCpuCelsius = 0.0;
    std::string statusSensores = "Sensor ACPI/WMI indisponivel ou sem Admin";
};

inline void lerInfoCPU(DadosDiagnostico& dados) {
    dados.nomeCPU = "Processador Desconhecido";
    dados.mhzCPU = 0;

    HKEY hKey = nullptr;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
        "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
        0, KEY_READ, &hKey) == ERROR_SUCCESS) {

        std::string nomeBuf(256, '\0');
        DWORD tamNome = static_cast<DWORD>(nomeBuf.size());
        if (RegQueryValueExA(hKey, "ProcessorNameString", nullptr, nullptr,
            reinterpret_cast<LPBYTE>(nomeBuf.data()), &tamNome) == ERROR_SUCCESS) {
            dados.nomeCPU = nomeBuf.c_str();
            dados.nomeCPU.erase(0, dados.nomeCPU.find_first_not_of(" \t"));
        }

        DWORD tamMhz = sizeof(DWORD);
        RegQueryValueExA(hKey, "~MHz", nullptr, nullptr, reinterpret_cast<LPBYTE>(&dados.mhzCPU), &tamMhz);
        RegCloseKey(hKey);
    }
}

inline void lerInfoGPU(DadosDiagnostico& dados) {
    dados.nomeGPU = "Adaptador Grafico Padrao";
    dados.vramGpuMB = 0.0;

    IDXGIFactory* pFactory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory(IID_IDXGIFactory, reinterpret_cast<void**>(&pFactory))) && pFactory) {
        IDXGIAdapter* pAdapter = nullptr;
        if (SUCCEEDED(pFactory->EnumAdapters(0, &pAdapter)) && pAdapter) {
            DXGI_ADAPTER_DESC desc{};
            if (SUCCEEDED(pAdapter->GetDesc(&desc))) {
                int len = WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, nullptr, 0, nullptr, nullptr);
                if (len > 0) {
                    std::string utf8(len - 1, '\0');
                    WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, utf8.data(), len, nullptr, nullptr);
                    dados.nomeGPU = utf8;
                }
                dados.vramGpuMB = desc.DedicatedVideoMemory / (1024.0 * 1024.0);
            }
            pAdapter->Release();
        }
        pFactory->Release();
    }
}

inline void lerTodosDiscos(DadosDiagnostico& dados) {
    dados.discos.clear();
    DWORD mask = GetLogicalDrives();

    for (char letra = 'A'; letra <= 'Z'; letra++) {
        if (mask & (1 << (letra - 'A'))) {
            std::string root = std::string(1, letra) + ":\\";
            if (GetDriveTypeA(root.c_str()) == DRIVE_FIXED) {
                ULARGE_INTEGER livreUsuario{}, totalBytes{}, totalLivre{};
                if (GetDiskFreeSpaceExA(root.c_str(), &livreUsuario, &totalBytes, &totalLivre)) {
                    InfoDisco d;
                    d.letra = letra;
                    d.totalGB = totalBytes.QuadPart / (1024.0 * 1024.0 * 1024.0);
                    d.livreGB = totalLivre.QuadPart / (1024.0 * 1024.0 * 1024.0);
                    dados.discos.push_back(d);
                }
            }
        }
    }
}

inline void lerTemperaturaWMI(DadosDiagnostico& dados) {
    dados.tempDisponivel = false;
    dados.tempCpuCelsius = 0.0;
    dados.statusSensores = "Sensor ACPI/WMI indisponivel ou sem Admin";

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool comIniciado = SUCCEEDED(hr);

    IWbemLocator* pLoc = nullptr;
    hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER, IID_IWbemLocator, reinterpret_cast<LPVOID*>(&pLoc));
    if (FAILED(hr) || !pLoc) {
        if (comIniciado) CoUninitialize();
        return;
    }

    IWbemServices* pSvc = nullptr;
    BSTR ns = SysAllocString(L"ROOT\\WMI");
    hr = pLoc->ConnectServer(ns, nullptr, nullptr, nullptr, 0, nullptr, nullptr, &pSvc);
    SysFreeString(ns);

    if (SUCCEEDED(hr) && pSvc) {
        CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
            RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);

        IEnumWbemClassObject* pEnumerator = nullptr;
        BSTR wql = SysAllocString(L"WQL");
        BSTR query = SysAllocString(L"SELECT CurrentTemperature FROM MSAcpi_ThermalZoneTemperature");

        hr = pSvc->ExecQuery(wql, query,
            WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &pEnumerator);

        SysFreeString(wql);
        SysFreeString(query);

        if (SUCCEEDED(hr) && pEnumerator) {
            IWbemClassObject* pclsObj = nullptr;
            ULONG uReturn = 0;

            if (pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn) == S_OK && uReturn > 0) {
                VARIANT vtProp;
                VariantInit(&vtProp);
                if (SUCCEEDED(pclsObj->Get(L"CurrentTemperature", 0, &vtProp, nullptr, nullptr))) {
                    if (vtProp.vt == VT_I4 || vtProp.vt == VT_UI4) {
                        double kelvinDecimos = static_cast<double>(vtProp.lVal);
                        dados.tempCpuCelsius = (kelvinDecimos / 10.0) - 273.15;
                        dados.tempDisponivel = true;
                        dados.statusSensores = "Sensor ACPI Ativo (Zona Termica 0)";
                    }
                }
                VariantClear(&vtProp);
                pclsObj->Release();
            }
            pEnumerator->Release();
        }
        pSvc->Release();
    }
    pLoc->Release();
    if (comIniciado) CoUninitialize();
}

inline std::string lerStringSMBIOS(const BYTE* inicioStrings, int indice) {
    if (indice <= 0) return "N/A";
    const char* ptr = reinterpret_cast<const char*>(inicioStrings);
    for (int i = 1; i < indice; i++) {
        size_t len = std::strlen(ptr);
        if (len == 0) return "N/A";
        ptr += len + 1;
    }
    return (*ptr) ? std::string(ptr) : "N/A";
}

inline void lerDadosSMBIOS(DadosDiagnostico& dados) {
    dados.biosFabricante = "N/A";
    dados.biosVersao = "N/A";
    dados.biosData = "N/A";
    dados.placaFabricante = "N/A";
    dados.placaProduto = "N/A";
    dados.placaSerial = "N/A";

    DWORD tamanho = GetSystemFirmwareTable(0x52534D42, 0, nullptr, 0);
    if (tamanho == 0) return;

    std::vector<BYTE> buffer(tamanho);
    if (GetSystemFirmwareTable(0x52534D42, 0, buffer.data(), tamanho) == tamanho) {
        const BYTE* ptr = buffer.data() + 8;
        const BYTE* fim = buffer.data() + tamanho;

        while (ptr + 4 < fim) {
            BYTE tipo = *ptr;
            BYTE len = *(ptr + 1);
            if (len < 4 || ptr + len > fim) break;

            const BYTE* inicioStrings = ptr + len;

            if (tipo == 0 && len >= 0x12) {
                dados.biosFabricante = lerStringSMBIOS(inicioStrings, *(ptr + 4));
                dados.biosVersao     = lerStringSMBIOS(inicioStrings, *(ptr + 5));
                dados.biosData       = lerStringSMBIOS(inicioStrings, *(ptr + 8));
            } else if (tipo == 2 && len >= 0x08) {
                dados.placaFabricante = lerStringSMBIOS(inicioStrings, *(ptr + 4));
                dados.placaProduto    = lerStringSMBIOS(inicioStrings, *(ptr + 5));
                dados.placaSerial     = lerStringSMBIOS(inicioStrings, *(ptr + 7));
            }

            const BYTE* prox = inicioStrings;
            while (prox + 1 < fim && !(*prox == 0 && *(prox + 1) == 0)) {
                prox++;
            }
            ptr = prox + 2;
        }
    }
}

inline void lerBateriaAvancada(DadosDiagnostico& dados) {
    dados.capFabricaMWh = 0;
    dados.capAtualMWh = 0;
    dados.desgastePorcento = 0.0;

    HDEVINFO hdev = SetupDiGetClassDevsA(&GUID_DEVCLASS_BATTERY, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (hdev == INVALID_HANDLE_VALUE) return;

    SP_DEVICE_INTERFACE_DATA did{};
    did.cbSize = sizeof(did);

    if (SetupDiEnumDeviceInterfaces(hdev, nullptr, &GUID_DEVCLASS_BATTERY, 0, &did)) {
        DWORD cbRequired = 0;
        SetupDiGetDeviceInterfaceDetailA(hdev, &did, nullptr, 0, &cbRequired, nullptr);
        std::vector<BYTE> detailBuf(cbRequired);
        auto pdidd = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_A>(detailBuf.data());
        pdidd->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A);

        if (SetupDiGetDeviceInterfaceDetailA(hdev, &did, pdidd, cbRequired, &cbRequired, nullptr)) {
            HANDLE hBattery = CreateFileA(pdidd->DevicePath, GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

            if (hBattery != INVALID_HANDLE_VALUE) {
                BATTERY_QUERY_INFORMATION bqi{};
                DWORD dwWait = 0, dwOut = 0;

                if (DeviceIoControl(hBattery, IOCTL_BATTERY_QUERY_TAG, &dwWait, sizeof(dwWait),
                    &bqi.BatteryTag, sizeof(bqi.BatteryTag), &dwOut, nullptr) && bqi.BatteryTag) {

                    BATTERY_INFORMATION bi{};
                    bqi.InformationLevel = BatteryInformation;
                    if (DeviceIoControl(hBattery, IOCTL_BATTERY_QUERY_INFORMATION, &bqi, sizeof(bqi),
                        &bi, sizeof(bi), &dwOut, nullptr)) {

                        dados.capFabricaMWh = bi.DesignedCapacity;
                        dados.capAtualMWh = bi.FullChargedCapacity;
                        if (bi.DesignedCapacity > 0 && bi.FullChargedCapacity <= bi.DesignedCapacity) {
                            dados.desgastePorcento = 100.0 * (1.0 - (static_cast<double>(bi.FullChargedCapacity) / bi.DesignedCapacity));
                        }
                    }
                }
                CloseHandle(hBattery);
            }
        }
    }
    SetupDiDestroyDeviceInfoList(hdev);
}

inline void lerSaudeSMART(DadosDiagnostico& dados) {
    dados.smartDisponivel = false;
    dados.smartFalhaPrevista = false;
    dados.statusSmart = "Execute como Administrador para ler";

    HANDLE hDrive = CreateFileA("\\\\.\\PhysicalDrive0", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);

    if (hDrive == INVALID_HANDLE_VALUE) return;

    STORAGE_PREDICT_FAILURE spf{};
    DWORD bytesRetornados = 0;

    if (DeviceIoControl(hDrive, IOCTL_STORAGE_PREDICT_FAILURE, nullptr, 0,
        &spf, sizeof(spf), &bytesRetornados, nullptr)) {
        dados.smartDisponivel = true;
        dados.smartFalhaPrevista = (spf.PredictFailure != 0);
        if (dados.smartFalhaPrevista) {
            dados.statusSmart = "ALERTA CRITICO: Falha iminente detectada!";
        } else {
            dados.statusSmart = "SAUDAVEL (Nenhum erro critico S.M.A.R.T.)";
        }
    } else {
        dados.statusSmart = "Controlador NVMe/RAID nao expoe S.M.A.R.T. padrao";
    }
    CloseHandle(hDrive);
}

inline void lerUsoCPU(DadosDiagnostico& dados) {
    static ULONGLONG prevIdle = 0, prevKernel = 0, prevUser = 0;
    FILETIME ftIdle{}, ftKernel{}, ftUser{};

    if (GetSystemTimes(&ftIdle, &ftKernel, &ftUser)) {
        ULONGLONG idle = (static_cast<ULONGLONG>(ftIdle.dwHighDateTime) << 32) | ftIdle.dwLowDateTime;
        ULONGLONG kernel = (static_cast<ULONGLONG>(ftKernel.dwHighDateTime) << 32) | ftKernel.dwLowDateTime;
        ULONGLONG user = (static_cast<ULONGLONG>(ftUser.dwHighDateTime) << 32) | ftUser.dwLowDateTime;

        if (prevKernel > 0 || prevUser > 0) {
            ULONGLONG diffIdle = idle - prevIdle;
            ULONGLONG diffTotal = (kernel - prevKernel) + (user - prevUser);
            if (diffTotal > 0) {
                double uso = 100.0 * (1.0 - (static_cast<double>(diffIdle) / static_cast<double>(diffTotal)));
                dados.usoCpuPorcento = (uso < 0.0) ? 0.0 : (uso > 100.0 ? 100.0 : uso);
            }
        }
        prevIdle = idle;
        prevKernel = kernel;
        prevUser = user;
    }
}

inline void lerUsoGPU(DadosDiagnostico& dados) {
    static PDH_HQUERY hQuery = nullptr;
    static PDH_HCOUNTER hCounter = nullptr;
    static bool pdhIniciado = false;

    if (!pdhIniciado) {
        if (PdhOpenQueryA(nullptr, 0, &hQuery) == ERROR_SUCCESS) {
            if (PdhAddEnglishCounterA(hQuery, "\\GPU Engine(*engtype_3D)\\Utilization Process", 0, &hCounter) == ERROR_SUCCESS) {
                PdhCollectQueryData(hQuery);
                pdhIniciado = true;
            }
        }
        return;
    }

    if (PdhCollectQueryData(hQuery) == ERROR_SUCCESS) {
        DWORD bufferSize = 0, itemCount = 0;
        if (PdhGetFormattedCounterArrayA(hCounter, PDH_FMT_DOUBLE, &bufferSize, &itemCount, nullptr) == static_cast<PDH_STATUS>(PDH_MORE_DATA) && bufferSize > 0) {
            std::vector<BYTE> buffer(bufferSize);
            auto items = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_A*>(buffer.data());
            if (PdhGetFormattedCounterArrayA(hCounter, PDH_FMT_DOUBLE, &bufferSize, &itemCount, items) == ERROR_SUCCESS) {
                double soma = 0.0;
                for (DWORD i = 0; i < itemCount; i++) {
                    const auto& item = *(items + i);
                    if (item.FmtValue.CStatus == ERROR_SUCCESS) {
                        soma += item.FmtValue.doubleValue;
                    }
                }
                dados.usoGpuPorcento = (soma > 100.0) ? 100.0 : (soma < 0.0 ? 0.0 : soma);
            }
        } else {
            dados.usoGpuPorcento = 0.0;
        }
    }
}

inline void atualizarDadosHardware(DadosDiagnostico& dados, bool lerEstaticos) {
    static int contadorWMI = 0;

    std::string compBuf(MAX_COMPUTERNAME_LENGTH + 2, '\0');
    DWORD tamanhoNome = static_cast<DWORD>(compBuf.size());
    if (GetComputerNameA(compBuf.data(), &tamanhoNome)) {
        dados.nomeComputador = compBuf.c_str();
    } else {
        dados.nomeComputador = "Desconhecido";
    }

    SYSTEM_INFO sysInfo{};
    GetNativeSystemInfo(&sysInfo);
    dados.nucleosLogicos = sysInfo.dwNumberOfProcessors;
    dados.uptimeSegundos = GetTickCount64() / 1000;

    MEMORYSTATUSEX memInfo{};
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    if (GlobalMemoryStatusEx(&memInfo)) {
        dados.usoRamPorcento = memInfo.dwMemoryLoad;
        dados.ramTotalGB = memInfo.ullTotalPhys / (1024.0 * 1024.0 * 1024.0);
        dados.ramLivreGB = memInfo.ullAvailPhys / (1024.0 * 1024.0 * 1024.0);
    }

    SYSTEM_POWER_STATUS power{};
    if (GetSystemPowerStatus(&power)) {
        if (power.BatteryFlag == 128 || power.BatteryFlag == 255) {
            dados.temBateria = false;
        } else {
            dados.temBateria = true;
            dados.carregando = (power.ACLineStatus == 1);
            dados.cargaPorcento = (power.BatteryLifePercent <= 100) ? power.BatteryLifePercent : 0;
        }
    }

    lerTodosDiscos(dados);

    if (lerEstaticos || contadorWMI >= 3) {
        lerTemperaturaWMI(dados);
        contadorWMI = 0;
    } else {
        contadorWMI++;
    }

    if (lerEstaticos) {
        lerInfoCPU(dados);
        lerInfoGPU(dados);
        lerDadosSMBIOS(dados);
        if (dados.temBateria) lerBateriaAvancada(dados);
        lerSaudeSMART(dados);
    }
    lerUsoCPU(dados);
    lerUsoGPU(dados);
}

