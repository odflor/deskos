param(
    [Parameter(Mandatory = $false)]
    [Alias('Mensaje')]
    [string] $Message = ''
)

$ErrorActionPreference = 'Stop'

Set-Location (Split-Path -Parent $MyInvocation.MyCommand.Path)

$branch = git branch --show-current
if ($LASTEXITCODE -ne 0) {
    throw 'Cannot query Git. Check that Git is installed.'
}
if ($branch -cne 'main') {
    throw 'This script requires main. Run git switch main first.'
}

$status = git status --porcelain
if ($LASTEXITCODE -ne 0) {
    throw 'Cannot read repository status.'
}
if ($status -match '^(UU|AA|DD|AU|UA|DU|UD) ') {
    Write-Host 'Resolve conflicts before committing or pushing.' -ForegroundColor Red
    git status
    exit 1
}
if ($status) {
    if ([string]::IsNullOrWhiteSpace($Message)) {
        $Message = Read-Host 'Enter the commit message'
    }
    if ([string]::IsNullOrWhiteSpace($Message)) {
        throw 'A commit message is required.'
    }

    Write-Host 'Staging changes...' -ForegroundColor Cyan
    git add -A
    if ($LASTEXITCODE -ne 0) {
        throw 'Cannot stage changes.'
    }
    git commit -m $Message
    if ($LASTEXITCODE -ne 0) {
        throw 'Cannot create the commit.'
    }
}

Write-Host "Pushing changes to origin/main..." -ForegroundColor Cyan
git push --set-upstream origin "refs/heads/main:refs/heads/main"
if ($LASTEXITCODE -ne 0) {
    throw 'Push failed. Check the error above. If the remote is ahead, run download-changes first.'
}
Write-Host "Branch main is up to date on origin." -ForegroundColor Green
