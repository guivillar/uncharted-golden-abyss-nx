@echo off
rem build.cmd "C:\...\PCSA00029\recomp" : monta o port no Windows, com o Docker
if "%~1"=="" (echo uso: build.cmd "pasta recomp gerada pelo abyssport" & exit /b 1)
docker run --rm -v "%~dp0.:/w" -v "%~1:/recomp:ro" devkitpro/devkita64:latest bash /w/scripts/build.sh /recomp
