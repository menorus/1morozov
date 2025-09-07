#include "MyForm.h"

using namespace My1morozov;
[STAThreadAttribute]
int main()
{

    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);
    Application::Run(gcnew MyForm());

    return 0;
}
