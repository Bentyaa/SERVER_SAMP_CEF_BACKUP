import test from "node:test";
import assert from "node:assert/strict";
import { simulateServerEvent, getMockEmittedEvents } from "../src/bridge/cef-bridge.js";

test("NPC rental has one centered action after repeated updates and preserves its id", async () => {
  const elements = {};
  const element = () => ({
    children: [],
    set textContent(value) { this.children = []; this.text = value; },
    classList: { toggle() {}, add() {}, remove() {} },
    addEventListener(name, fn) { this[name] = fn; },
    append(...items) { this.children.push(...items); },
    appendChild(child) { this.children.push(child); },
    blur() {}
  });
  globalThis.document = {
    getElementById: id => elements[id] ??= element(), createElement: element,
    querySelectorAll: () => [], addEventListener() {}
  };
  globalThis.window = { addEventListener() {} };
  try {
    await import("../src/pages/oxtarget/oxtarget.js");
    simulateServerEvent("target:visible", true);
    const rental = { id: 19, label: "Sewa Kendaraan Rental", icon: "car" };
    const show = options => simulateServerEvent("target:setTarget", JSON.stringify({ options }));
    show([rental, { id: 20, label: "Info" }]);
    const wrapper = elements.optionsWrapper;
    assert.equal(wrapper.children[0].children.length, 2);
    show([rental]);
    show([rental]);
    assert.equal(wrapper.children.length, 1);
    const [grid] = wrapper.children;
    assert.match(grid.className, /single/);
    assert.equal(grid.children.length, 1);
    assert.equal(grid.children[0].children[1].text, rental.label);
    grid.children[0].click();
    const [event] = getMockEmittedEvents();
    assert.equal(event.eventName, "target:select");
    assert.deepEqual(event.args, [19]);
  } finally {
    delete globalThis.document;
    delete globalThis.window;
  }
});
