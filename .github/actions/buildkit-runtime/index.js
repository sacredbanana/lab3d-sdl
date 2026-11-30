const fs = require("node:fs");

function main() {
  const variableNames = [
    "ACTIONS_RUNTIME_TOKEN",
    "ACTIONS_CACHE_URL",
    "ACTIONS_RESULTS_URL",
    "ACTIONS_CACHE_SERVICE_V2",
  ];
  const token = process.env.ACTIONS_RUNTIME_TOKEN;
  const envFile = process.env.GITHUB_ENV;

  if (!token) {
    console.log("ACTIONS_RUNTIME_TOKEN is unavailable; BuildKit cache credentials were not exposed.");
    return;
  }
  if (!process.env.ACTIONS_CACHE_URL && !process.env.ACTIONS_RESULTS_URL) {
    console.log("No GitHub Actions cache service URL is available; BuildKit cache credentials were not exposed.");
    return;
  }
  if (!envFile) {
    console.log("GITHUB_ENV is unavailable; BuildKit cache credentials were not exposed.");
    return;
  }

  console.log(`::add-mask::${token}`);

  let envText = '';
  for (const name of variableNames) {
    let value = process.env[name];
    if (value) {
      value = value.replace(/[\r\n]/g, '');
      envText += `${name}=${value}\n`;
    }
  }

  try {
    if (envText) {
      fs.appendFileSync(envFile, envText);
    }
  } catch (error) {
    console.log(`Could not expose BuildKit cache credentials: ${error.message}`);
  }
}

main();
