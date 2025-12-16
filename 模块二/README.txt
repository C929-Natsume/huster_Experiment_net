cd ./lab2

开发平台：Visual Studio Code
	Version: 1.107.0 (user setup)
	Commit: 618725e67565b290ba4da6fe2d29f8fa1d4e3622
	Date: 2025-12-10T07:43:47.883Z
	Electron: 39.2.3
	ElectronBuildId: 12895514
	Chromium: 142.0.7444.175
	Node.js: 22.21.1
	V8: 14.2.231.21-electron.0
	OS: Windows_NT x64 10.0.26200、

第三方组件：Oracle VirtualBox 版本 7.1.10 r169112 (Qt6.5.3)

编译步骤：	cd ./StopWait/build/
		cmake..
		make 

运行说明：	bash ./check.sh -x ./StopWait/bin/gbn -i input.txt
		bash ./check.sh -x ./StopWait/bin/sr -i input.txt
		bash ./check.sh -x ./StopWait/bin/tcp -i input.txt