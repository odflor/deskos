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
if (!$branch) {
    throw 'Switch to a local branch first. HEAD is detached.'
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

Write-Host "Pushing changes to origin/$branch..." -ForegroundColor Cyan
git push --set-upstream origin "refs/heads/${branch}:refs/heads/$branch"
if ($LASTEXITCODE -ne 0) {
    throw 'Push failed. Check the error above. If the remote is ahead, run download-changes first.'
}
Write-Host "Branch $branch is up to date on origin." -ForegroundColor Green
