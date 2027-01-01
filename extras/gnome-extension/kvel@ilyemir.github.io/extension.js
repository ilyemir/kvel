import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import St from 'gi://St';

import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import * as PanelMenu from 'resource:///org/gnome/shell/ui/panelMenu.js';
import * as PopupMenu from 'resource:///org/gnome/shell/ui/popupMenu.js';

const STATE_DOT_CLASS = {
    focus: 'kvel-dot-focus',
    deep_flow: 'kvel-dot-deep',
    overflow: 'kvel-dot-overflow',
    break: 'kvel-dot-break',
    paused: 'kvel-dot-paused',
    idle: 'kvel-dot-idle',
    offline: 'kvel-dot-offline',
};

function statusFilePath() {
    const rt = GLib.getenv('XDG_RUNTIME_DIR');
    if (rt && rt.length > 0) {
        return GLib.build_filenamev([rt, 'kvel-status.json']);
    }
    return `/tmp/kvel-${GLib.get_user_name()}-status.json`;
}

function kvelBinPath() {
    const local = GLib.build_filenamev([GLib.get_home_dir(), '.local', 'bin', 'kvel']);
    if (GLib.file_test(local, GLib.FileTest.IS_EXECUTABLE)) {
        return local;
    }
    if (GLib.file_test('/usr/bin/kvel', GLib.FileTest.IS_EXECUTABLE)) {
        return '/usr/bin/kvel';
    }
    return 'kvel';
}

function fmtHm(secs) {
    const h = Math.floor(secs / 3600);
    const m = Math.floor((secs % 3600) / 60);
    return h > 0 ? `${h}h ${m}m` : `${m}m`;
}

function isPidAlive(pid) {
    if (!pid || pid <= 1) return false;
    try {
        return GLib.file_test(`/proc/${pid}`, GLib.FileTest.IS_DIR);
    } catch (_e) {
        return false;
    }
}

export default class KvelExtension extends Extension {
    enable() {
        this._indicator = new PanelMenu.Button(0.0, 'KVEL', false);
        this._indicator.add_style_class_name('kvel-panel-button');

        this._box = new St.BoxLayout({
            style_class: 'kvel-panel-box',
            y_align: Clutter.ActorAlign.CENTER,
        });
        this._dot = new St.Label({
            text: '●',
            style_class: 'kvel-dot kvel-dot-offline',
            y_align: Clutter.ActorAlign.CENTER,
        });
        this._label = new St.Label({
            text: 'KVEL',
            style_class: 'kvel-label',
            y_align: Clutter.ActorAlign.CENTER,
        });
        this._box.add_child(this._dot);
        this._box.add_child(this._label);
        this._indicator.add_child(this._box);

        this._summaryItem = new PopupMenu.PopupMenuItem('KVEL is offline', {reactive: false});
        this._summaryItem.label.add_style_class_name('kvel-menu-summary');
        this._indicator.menu.addMenuItem(this._summaryItem);
        this._indicator.menu.addMenuItem(new PopupMenu.PopupSeparatorMenuItem());

        this._toggleItem = this._addAction('Start / Pause', '--toggle');
        this._addAction('Take Break', '--break');
        this._addAction('Finish Session', '--done');
        this._addAction('Switch World', '--next-world');
        this._ecoItem = this._addAction('Battery Saver (ECO)', '--eco-toggle');
        this._dndItem = this._addAction('Auto-DND', '--dnd-toggle');
        this._indicator.menu.addMenuItem(new PopupMenu.PopupSeparatorMenuItem());
        this._addAction('Open KVEL Window', '--show');

        this._indicator.connect('button-press-event', (_actor, event) => {
            if (event.get_button() === 2) {
                this._runCmd('--toggle');
                return Clutter.EVENT_STOP;
            }
            return Clutter.EVENT_PROPAGATE;
        });

        Main.panel.addToStatusArea(this.uuid, this._indicator, 0, 'right');

        this._file = Gio.File.new_for_path(statusFilePath());
        this._livenessId = null;
        this._monitor = null;
        this._monitorSignal = null;

        try {
            this._monitor = this._file.monitor_file(Gio.FileMonitorFlags.NONE, null);
            this._monitorSignal = this._monitor.connect('changed', () => {
                this._refresh();
            });
        } catch (_e) {
            this._monitor = null;
        }

        this._refresh();
    }

    _addAction(label, flag) {
        const item = new PopupMenu.PopupMenuItem(label);
        item.connect('activate', () => this._runCmd(flag));
        this._indicator.menu.addMenuItem(item);
        return item;
    }

    _runCmd(flag) {
        const bin = kvelBinPath();
        try {
            GLib.spawn_command_line_async(`${GLib.shell_quote(bin)} ${flag}`);
        } catch (_e) {
        }
    }

    _setDotState(state) {
        for (const cls of Object.values(STATE_DOT_CLASS)) {
            this._dot.remove_style_class_name(cls);
        }
        this._dot.add_style_class_name(STATE_DOT_CLASS[state] || 'kvel-dot-offline');
    }

    _setOffline() {
        this._setDotState('offline');
        this._label.set_text('KVEL');
        this._summaryItem.label.set_text('Offline: click Start / Pause to launch');
        this._toggleItem.label.set_text('Launch & Start');
        this._ecoItem.label.set_text('Battery Saver (ECO)');
        this._dndItem.label.set_text('Auto-DND');
        if (this._livenessId !== null) {
            GLib.source_remove(this._livenessId);
            this._livenessId = null;
        }
    }

    _ensureLivenessTimer() {
        if (this._livenessId !== null) return;
        this._livenessId = GLib.timeout_add_seconds(GLib.PRIORITY_LOW, 5, () => {
            this._refresh();
            return this._livenessId !== null ? GLib.SOURCE_CONTINUE : GLib.SOURCE_REMOVE;
        });
    }

    _refresh() {
        try {
            const [ok, bytes] = this._file.load_contents(null);
            if (!ok) {
                this._setOffline();
                return;
            }
            const raw = new TextDecoder('utf-8').decode(bytes);
            const data = JSON.parse(raw);
            if (!isPidAlive(data.pid)) {
                this._setOffline();
                return;
            }

            const state = data.state || 'idle';
            const disp = data.display || '00:00';
            const subj = data.subject || '';
            const world = data.world || '';
            const mode = data.mode || '';
            const eco = Boolean(data.eco);
            const dnd = Boolean(data.dnd);
            const today = fmtHm(Number(data.today_secs || 0));
            const goal = fmtHm(Number(data.goal_secs || 10800));
            const streak = Number(data.streak || 0);

            this._setDotState(state);
            const ecoSuffix = eco ? ' ECO' : '';
            if (state === 'idle') {
                this._label.set_text(`KVEL ${disp}${ecoSuffix}`);
            } else if (state === 'break') {
                this._label.set_text(`BRK ${disp}${ecoSuffix}`);
            } else {
                this._label.set_text(`${disp} · ${subj}${ecoSuffix}`);
            }
            this._summaryItem.label.set_text(
                `${world} · ${mode} · ${today}/${goal} · ${streak}d${eco ? ' · ECO' : ''}${dnd ? ' · DND' : ''}`
            );
            this._toggleItem.label.set_text(
                (state === 'focus' || state === 'deep_flow' || state === 'overflow' || state === 'break')
                    ? 'Pause'
                    : 'Start / Resume'
            );
            this._ecoItem.label.set_text(eco ? 'Battery Saver (ECO: ON)' : 'Battery Saver (ECO: OFF)');
            this._dndItem.label.set_text(dnd ? 'Auto-DND (ON)' : 'Auto-DND (OFF)');
            this._ensureLivenessTimer();
        } catch (_e) {
            this._setOffline();
        }
    }

    disable() {
        if (this._livenessId !== null) {
            GLib.source_remove(this._livenessId);
            this._livenessId = null;
        }
        if (this._monitor && this._monitorSignal !== null) {
            this._monitor.disconnect(this._monitorSignal);
            this._monitor.cancel();
        }
        this._monitorSignal = null;
        this._monitor = null;
        this._file = null;
        if (this._indicator) {
            this._indicator.destroy();
            this._indicator = null;
        }
    }
}
