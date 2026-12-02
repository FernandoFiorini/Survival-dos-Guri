@echo off
rem Survival dos Guri - compila o codigo (se precisar) e abre a Unreal.
rem Use este arquivo para abrir o projeto: evita o aviso "Missing SurvivalDosGuri Modules".

set ENGINE=D:\Epic Games\UE_5.8\Engine
set PROJECT=%~dp0SurvivalDosGuri.uproject

tasklist /FI "IMAGENAME eq UnrealEditor.exe" | find /I "UnrealEditor.exe" >nul
if not errorlevel 1 (
    echo A Unreal ja esta aberta. Feche ela antes ^(salve tudo^) e rode de novo.
    pause
    exit /b 1
)

echo Compilando o codigo do jogo... ^(se nada mudou, leva poucos segundos^)
call "%ENGINE%\Build\BatchFiles\Build.bat" SurvivalDosGuriEditor Win64 Development -Project="%PROJECT%" -WaitMutex
if errorlevel 1 (
    echo.
    echo *** A compilacao FALHOU. Nao abra a Unreal: mande o erro acima para o Claude. ***
    pause
    exit /b 1
)

echo Abrindo a Unreal...
start "" "%ENGINE%\Binaries\Win64\UnrealEditor.exe" "%PROJECT%"
