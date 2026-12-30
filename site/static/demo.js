// Runs the example plug-ins in the page, and shows the calls that they make to their host.

import { Host } from "./host.js";

// What each demo sends to its plug-in.
const requests = {
  greet: ({ name, greeting }) => ({ input: JSON.stringify({ name }), config: { greeting } }),
  count: () => ({ input: "", config: {} }),
  loud: ({ text }) => ({ input: text, config: {}, user: { shout: (value) => value.toUpperCase() } }),
};

const element = (tag, className, text) => {
  const node = document.createElement(tag);
  node.className = className;
  node.textContent = text;
  return node;
};

const line = (asks, answers, isValue, i) => {
  const item = document.createElement("li");
  item.style.setProperty("--i", i);
  item.append(element("span", "asks", asks), element("span", isValue ? "answers value" : "answers", answers));
  return item;
};

async function start(demo) {
  const form = demo.querySelector("form");
  const calls = demo.querySelector(".calls");
  const result = demo.querySelector(".result");
  const plugin = demo.dataset.plugin;
  let module;
  try {
    const response = await fetch(demo.dataset.module);
    if (!response.ok) throw new Error(`the server answered ${response.status}`);
    module = await WebAssembly.compile(await response.arrayBuffer());
  } catch (error) {
    result.textContent = `The plug-in did not load: ${error.message}`;
    return;
  }
  const host = new Host();
  const run = () => {
    const { input, config, user = {} } = requests[plugin](Object.fromEntries(new FormData(form)));
    let answer;
    try {
      answer = host.call(module, plugin, input, config, user);
    } catch (error) {
      result.textContent = `The plug-in stopped: ${error.message}`;
      return;
    }
    const first = element("li", "start", "");
    first.style.setProperty("--i", 0);
    first.append(element("span", "asks", ""), element("span", "answers", input ? `calls ${plugin} with ${input}` : `calls ${plugin}`));
    const lines = answer.calls.map(({ asks, answers, isValue }, i) => line(asks, answers, isValue, i + 1));
    calls.replaceChildren(first, ...lines);
    calls.classList.remove("run");
    void calls.offsetWidth; // Starts the animation again.
    calls.classList.add("run");
    result.style.setProperty("--n", lines.length + 1);
    result.replaceChildren(
      element("b", "", answer.code === 0 ? "Output" : `Error, exit code ${answer.code}`),
      answer.code === 0 ? answer.output : answer.error,
    );
  };
  form.addEventListener("submit", (event) => {
    event.preventDefault();
    run();
  });
  run();
}

document.querySelectorAll(".demo").forEach(start);

document.querySelectorAll(".code").forEach((figure) => {
  if (!navigator.clipboard) return;
  const button = element("button", "copy", "Copy");
  button.type = "button";
  button.addEventListener("click", async () => {
    await navigator.clipboard.writeText(figure.querySelector("pre").textContent);
    button.textContent = "Copied";
    setTimeout(() => (button.textContent = "Copy"), 1500);
  });
  figure.append(button);
});
