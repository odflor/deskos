$ErrorActionPreference = 'Stop'

Set-Location (Split-Path -Parent $MyInvocation.MyCommand.Path)

Write-Host 'Checking repository status...' -ForegroundColor Cyan
$status = git status --porcelain --untracked-files=no
if ($LASTEXITCODE -ne 0) {
    throw 'Cannot query Git. Check that Git is installed.'
}

if ($status -match '^(UU|AA|DD|AU|UA|DU|UD) ') {
    Write-Host 'Resolve conflicts before pulling changes.' -ForegroundColor Red
    git status
    exit 1
}

$branch = git branch --show-current
if ($LASTEXITCODE -ne 0) {
    throw 'Cannot determine the current branch.'
}
if (!$branch) {
    throw 'Switch to a local branch first. HEAD is detached.'
}

git ls-remote --exit-code --heads origin "refs/heads/$branch" | Out-Null
if ($LASTEXITCODE -eq 2) {
    Write-Host "No origin/$branch branch yet. Run upload-changes to publish it."
    exit 0
}
if ($LASTEXITCODE -ne 0) { throw 'Cannot query origin.' }
if ($status) { throw 'Commit or stash tracked changes before pulling.' }

Write-Host "Fetching origin/$branch..." -ForegroundColor Cyan
git fetch --no-tags origin "refs/heads/$branch"
if ($LASTEXITCODE -ne 0) { throw 'Cannot fetch the remote branch.' }
git merge-base HEAD FETCH_HEAD | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'The branches have no common history. Update cancelled.' }
git rebase FETCH_HEAD
if ($LASTEXITCODE -ne 0) {
    Write-Host 'Update failed. Check the Git error above.' -ForegroundColor Red
    git status
    exit 1
}

Write-Host 'Changes pulled successfully.' -ForegroundColor Green
