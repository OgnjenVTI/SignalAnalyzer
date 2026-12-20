#include "CSVFileDialog.h"

#include <windows.h>
#include <commdlg.h>

CSVLoadResult OpenCSVFile(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels
)
{
    char filePath[MAX_PATH] = {};

    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter =
        "CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags =
        OFN_PATHMUSTEXIST |
        OFN_FILEMUSTEXIST |
        OFN_NOCHANGEDIR;

    if (GetOpenFileNameA(&ofn))
    {
        if (csvReader.LoadFile(filePath))
        {
            selectedChannels.assign(
                csvReader.GetChannelCount(),
                false
            );

            if (!selectedChannels.empty())
                selectedChannels[0] = true;

            return CSVLoadResult::Loaded;
        }

        return CSVLoadResult::Error;
    }

    if (CommDlgExtendedError() == 0)
        return CSVLoadResult::Cancelled;

    return CSVLoadResult::Error;
}

#pragma comment(lib, "Comdlg32.lib")
