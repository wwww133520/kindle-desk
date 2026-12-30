// Shared, portable test paths. No machine-specific fallbacks: the test runner
// places rebuilt harnesses in build/test-bin, or KD36_BIN can point at another.
const path = require('path'), fs = require('fs');
const root = path.resolve(__dirname, '..');
const bin = process.env.KD36_BIN
  ? path.resolve(process.env.KD36_BIN)
  : path.join(root, 'build', 'test-bin');
module.exports = {
  root,
  bin,
  core: path.join(root, 'src', 'core'),
  generated: path.join(root, 'src', 'generated'),
  web: path.join(root, 'src', 'web'),
  region: path.join(root, 'config', 'regions', 'cn'),
  fonts: path.join(root, 'fonts'),
  previews: path.join(root, 'build', 'previews'),
  exe(name) { return path.join(bin, name + '.exe'); },
  file(...parts) { return path.join(root, ...parts); },
};
