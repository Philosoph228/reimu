#include <iostream>

extern "C" int RunWin32ProjectionProgram();

int main()
{
	const int result = RunWin32ProjectionProgram();
	if (result != 0) {
		std::cerr << "native Win32 projection: FAIL (step " << result << ")\n";
		return result;
	}
	std::cout << "native Win32 projection: PASS\n";
	return 0;
}
