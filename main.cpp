#include "ShawarmaUI.h"
#include "hardware.h"

#include <commdlg.h>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>

static DadosDiagnostico dadosPC;
static ShawarmaUI::Context g_ui;
static int abaAtual = 0;
static bool abrirDialogoExportar = false;

[[nodiscard]] static std::string FmtFloat(double val, int casas = 1) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(casas) << val;
    return ss.str();
}

[[nodiscard]] static ShawarmaUI::Color LoadColor(const ShawarmaUI::Context& ui, double pct) noexcept {
    if (pct >= 85.0) return ui.style.danger;
    if (pct >= 60.0) return ui.style.warning;
    return ui.style.success;
}

[[nodiscard]] static std::string GerarTextoRelatorio(const DadosDiagnostico& d) {
    std::ostringstream f;
    f << "=== RELATORIO DE DIAGNOSTICO DE HARDWARE ===\r\n\r\n";
    f << "--- SISTEMA, CPU & GPU ---\r\n"
      << "Host: " << d.nomeComputador << "\r\n"
      << "Processador: " << d.nomeCPU << " (" << d.mhzCPU << " MHz | " << d.nucleosLogicos << " Nucleos)\r\n"
      << "Placa de Video: " << d.nomeGPU << " (" << FmtFloat(d.vramGpuMB, 0) << " MB VRAM)\r\n"
      << "RAM: " << FmtFloat(d.ramLivreGB, 2) << " GB livre de " << FmtFloat(d.ramTotalGB, 2)
      << " GB (" << d.usoRamPorcento << "% em uso)\r\n\r\n";

    f << "--- PLACA-MAE E BIOS (SMBIOS) ---\r\n"
      << "Fabricante Placa: " << d.placaFabricante << "\r\n"
      << "Modelo: " << d.placaProduto << "\r\n"
      << "Serial: " << d.placaSerial << "\r\n"
      << "BIOS: " << d.biosFabricante << " | Versao: " << d.biosVersao << " | Data: " << d.biosData << "\r\n\r\n";

    f << "--- BATERIA ---\r\n";
    if (d.temBateria) {
        f << "Carga: " << d.cargaPorcento << "% | Fabrica: " << d.capFabricaMWh
          << " mWh | Atual: " << d.capAtualMWh << " mWh | Desgaste: " << FmtFloat(d.desgastePorcento, 1) << "%\r\n\r\n";
    } else {
        f << "Sem bateria detectada (Desktop)\r\n\r\n";
    }

    f << "--- ARMAZENAMENTO E S.M.A.R.T. ---\r\n";
    for (const auto& disco : d.discos) {
        f << "Unidade " << disco.letra << ":\\ -> " << FmtFloat(disco.livreGB, 1)
          << " GB livre de " << FmtFloat(disco.totalGB, 1) << " GB\r\n";
    }
    f << "Status SMART (Disco 0): " << d.statusSmart << "\r\n\r\n";

    f << "--- SENSORES E TERMICAS ---\r\n";
    if (d.tempDisponivel) {
        f << "Temperatura ACPI/CPU: " << FmtFloat(d.tempCpuCelsius, 1) << " C (" << d.statusSensores << ")\r\n";
    } else {
        f << "Temperatura: Indisponivel (" << d.statusSensores << ")\r\n";
    }
    return f.str();
}

static void CopiarTextoClipboard(HWND hwnd, std::string_view utf8) {
    std::wstring wide = ShawarmaUI::Context::Utf8ToWide(utf8);
    if (wide.empty()) return;
    if (OpenClipboard(hwnd)) {
        EmptyClipboard();
        size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (hMem) {
            void* ptr = GlobalLock(hMem);
            if (ptr) {
                std::memcpy(ptr, wide.c_str(), bytes);
                GlobalUnlock(hMem);
                SetClipboardData(CF_UNICODETEXT, hMem);
            } else {
                GlobalFree(hMem);
            }
        }
        CloseClipboard();
    }
}

static void ExportarRelatorioDialog(HWND hwnd, const DadosDiagnostico& d) {
    std::array<wchar_t, MAX_PATH> fileBuf{};
    constexpr std::wstring_view kDefaultName = L"Relatorio_Diagnostico.txt";
    std::copy(kDefaultName.begin(), kDefaultName.end(), fileBuf.begin());

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"Arquivo de Texto (*.txt)\0*.txt\0Todos os Arquivos (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf.data();
    ofn.nMaxFile = static_cast<DWORD>(fileBuf.size());
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (!GetSaveFileNameW(&ofn)) return;

    std::filesystem::path outPath(fileBuf.data());
    std::ofstream f(outPath, std::ios::binary | std::ios::trunc);
    if (!f) {
        g_ui.Toast("Erro ao salvar relatorio!", g_ui.style.danger);
        return;
    }

    std::string texto = GerarTextoRelatorio(d);
    f.write(texto.data(), static_cast<std::streamsize>(texto.size()));
    f.close();
    g_ui.Toast("Relatorio .TXT salvo com sucesso!", g_ui.style.success);
}

static void RenderUI(ShawarmaUI::Context& ui) {
    ShawarmaUI::Color accentCol = ui.style.accent;

    int availLogicalW = static_cast<int>(ui.GetAvailWidth() / ui.dpiScale);
    int themeBtnW = 145;
    int tabsW = availLogicalW - themeBtnW - ui.style.itemSpacingX;

    if (tabsW >= 260) {
        ui.SegmentedControl(abaAtual, { "Resumo", "Placa Mãe", "Discos", "Sensores" }, tabsW, 30);
        ui.SameLine();
        ui.ThemeSwitcherButton(themeBtnW, 30);
    } else {
        ui.SegmentedControl(abaAtual, { "Resumo", "Placa Mãe", "Discos", "Sensores" }, -1, 30);
        ui.ThemeSwitcherButton(-1, 28);
    }
    ui.Spacing(4);

    if (abaAtual == 0) {
        if (auto panel = ui.Panel()) {
            ui.Text("Host: " + dadosPC.nomeComputador, true);

            ULONGLONG horas = dadosPC.uptimeSegundos / 3600;
            ULONGLONG mins = (dadosPC.uptimeSegundos % 3600) / 60;
            std::string uptimeStr = "Ligado: " + std::to_string(horas) + "h " + std::to_string(mins) + "m";
            ui.SameLineRight(ui.GetTextWidth(uptimeStr) + 4)
              .TextColored(ui.style.textDim, uptimeStr);

            ui.Separator();

            std::string cpuPctStr = FmtFloat(dadosPC.usoCpuPorcento, 0) + "%";
            ui.Text("CPU: " + dadosPC.nomeCPU + " (" + std::to_string(dadosPC.nucleosLogicos) + " Nucleos)");
            ui.ProgressBar(static_cast<float>(dadosPC.usoCpuPorcento / 100.0), -1, 16, LoadColor(ui, dadosPC.usoCpuPorcento), cpuPctStr);

            std::string gpuPctStr = FmtFloat(dadosPC.usoGpuPorcento, 0) + "%";
            ui.Text("GPU: " + dadosPC.nomeGPU + " (" + FmtFloat(dadosPC.vramGpuMB, 0) + " MB VRAM)");
            ui.ProgressBar(static_cast<float>(dadosPC.usoGpuPorcento / 100.0), -1, 16, LoadColor(ui, dadosPC.usoGpuPorcento), gpuPctStr);

            std::string ramPctStr = std::to_string(dadosPC.usoRamPorcento) + "%";
            ui.Text("Memoria RAM: " + FmtFloat(dadosPC.ramLivreGB, 2) + " GB livre de " + FmtFloat(dadosPC.ramTotalGB, 2) + " GB");
            ui.ProgressBar(static_cast<float>(dadosPC.usoRamPorcento / 100.0), -1, 16, LoadColor(ui, dadosPC.usoRamPorcento), ramPctStr);

            ui.SeparatorText("SAUDE REAL DA BATERIA", accentCol);

            if (!dadosPC.temBateria) {
                ui.Badge("Desktop (Sem Bateria)", ui.style.textDim);
            } else {
                std::string batPctStr = std::to_string(dadosPC.cargaPorcento) + "%";
                ui.Text("Status: " + std::string(dadosPC.carregando ? "Conectado na tomada" : "Descarregando"));
                ShawarmaUI::Color batCol = (dadosPC.cargaPorcento <= 20 && !dadosPC.carregando) ? ui.style.danger : ui.style.success;
                ui.ProgressBar(static_cast<float>(dadosPC.cargaPorcento / 100.0), -1, 16, batCol, batPctStr);

                ui.KeyValue("Capacidade", std::to_string(dadosPC.capAtualMWh) + " / " +
                            std::to_string(dadosPC.capFabricaMWh) + " mWh (Desgaste: " +
                            FmtFloat(dadosPC.desgastePorcento, 1) + "%)");
            }
        }

    } else if (abaAtual == 1) {
        if (auto p1 = ui.Panel("PLACA-MAE (FIRMWARE SMBIOS)", accentCol)) {
            ui.KeyValue("Fabricante", dadosPC.placaFabricante);
            ui.KeyValue("Modelo da Placa", dadosPC.placaProduto);
            ui.KeyValue("Numero de Serie", dadosPC.placaSerial);
        }

        if (auto p2 = ui.Panel("INFORMACOES DA BIOS / UEFI", accentCol)) {
            ui.KeyValue("Fabricante BIOS", dadosPC.biosFabricante);
            ui.KeyValue("Versao", dadosPC.biosVersao);
            ui.KeyValue("Data da Compilacao", dadosPC.biosData);
        }

    } else if (abaAtual == 2) {
        if (auto p1 = ui.Panel("UNIDADES DE ARMAZENAMENTO", accentCol)) {
            for (const auto& disco : dadosPC.discos) {
                double usado = disco.totalGB - disco.livreGB;
                double pctUsado = (disco.totalGB > 0) ? (usado * 100.0 / disco.totalGB) : 0.0;
                std::string diskPctStr = FmtFloat(pctUsado, 0) + "%";
                ui.Text("Unidade (" + std::string(1, disco.letra) + ":) - " +
                        FmtFloat(disco.livreGB, 1) + " GB livre de " + FmtFloat(disco.totalGB, 1) + " GB");
                ui.ProgressBar(static_cast<float>(pctUsado / 100.0), -1, 16, LoadColor(ui, pctUsado), diskPctStr);
            }
        }

        if (auto p2 = ui.Panel("DIAGNOSTICO FISICO S.M.A.R.T. (DISCO 0)", accentCol)) {
            ui.Badge(dadosPC.statusSmart, dadosPC.smartFalhaPrevista ? ui.style.danger : ui.style.success);
        }

    } else if (abaAtual == 3) {
        if (auto p1 = ui.Panel("MONITORAMENTO TERMICO (ACPI / WMI)", accentCol)) {
            ui.KeyValue("Status", dadosPC.statusSensores);

            if (dadosPC.tempDisponivel) {
                std::string tempStr = FmtFloat(dadosPC.tempCpuCelsius, 1) + " C";
                ui.Text("Temperatura Zona Termica:");
                ui.ProgressBar(static_cast<float>(dadosPC.tempCpuCelsius / 100.0), -1, 18, LoadColor(ui, dadosPC.tempCpuCelsius), tempStr);
            } else {
                ui.TextColored(ui.style.textDim, "Nota: Placas desktop sem zona ACPI exigem driver kernel.");
            }
        }
    }

    int act = ui.ButtonRow({ "Reler Hardware", "Copiar Resumo", "Exportar .TXT" }, 30);
    if (act == 0) {
        atualizarDadosHardware(dadosPC, true);
        ui.Toast("Hardware relido com sucesso!", ui.style.success);
    } else if (act == 1) {
        CopiarTextoClipboard(ui.hwnd, GerarTextoRelatorio(dadosPC));
        ui.Toast("Diagnostico copiado para a area de transferencia!", ui.style.success);
    } else if (act == 2) {
        abrirDialogoExportar = true;
    }

    ui.AutoResizeWindowHeight();
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    HICON customIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(1));
    g_ui.ApplyTheme(ShawarmaUI::Theme::TealGold);
    g_ui.EnableThemePersistence(L"DiagnosticoHardware");

    if (!g_ui.Create("Diagnostico Avancado - PC & Notebook", 560, 480, customIcon)) {
        return 1;
    }

    atualizarDadosHardware(dadosPC, true);

    SetTimer(g_ui.hwnd, 2, 1000, nullptr);
    g_ui.onTimer = []() {
        if (abrirDialogoExportar) {
            abrirDialogoExportar = false;
            ExportarRelatorioDialog(g_ui.hwnd, dadosPC);
        } else {
            atualizarDadosHardware(dadosPC, false);
        }
    };

    g_ui.Run(RenderUI);
    KillTimer(g_ui.hwnd, 2);
    return 0;
}
