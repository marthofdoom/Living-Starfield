#include "Session.h"

#include "Log.h"
#include "Notice.h"
#include "SettingLimits.h"

#include <algorithm>
#include <cmath>

namespace ls::save
{
	namespace
	{
		std::uint64_t Mix(std::uint64_t x)  // splitmix64
		{
			x += 0x9E3779B97F4A7C15u;
			x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9u;
			x = (x ^ (x >> 27)) * 0x94D049BB133111EBu;
			return x ^ (x >> 31);
		}
	}

	void Session::Start(const Outside& outside)
	{
		const std::lock_guard hold(lock_);
		started_ = ended_ = good_ = 0;
		force_ = false;
		preciseFor_ = 0;
		out_ = outside;
		have_ = trusted_ = newer_ = startClock_ = loadedClock_ = false;
		ids_ = Ids{};
		state_ = State{};
		stamp_ = goodSeen_ = hour_ = 0;
		fileDays_.reset();
		options_.clear();
		names_ = PlugTable{};
		blocked_.clear();
		keys_ = 0;
		states_ = 0;
		cells.Forget();
	}

	// ---------------------------------------------------------------- the load worker

	void Session::PreLoad()
	{
		preciseFor_.store(0, std::memory_order_release);
		if (LoadOpen()) {  // one load at a time, by reading: the last one was left between its reader and its after-load work
			ended_.store(started_.load(std::memory_order_acquire), std::memory_order_release);
		}
		cells.ReadRaw(beforeLoad_);
		started_.fetch_add(1, std::memory_order_acq_rel);
		constexpr Cells::Raw zero = {};
		cells.WriteRaw(zero);  // so a save without the globals reads as zero
		if (out_.spine) {
			out_.spine->ForgetBand();  // no save holds the band global or the presence rows: they would be those of the world that is left
		}
	}

	void Session::EndFailedLoad()
	{
		if (!LoadOpen()) {
			return;
		}
		cells.WriteRaw(beforeLoad_);
		force_.store(true, std::memory_order_release);
		ended_.fetch_add(1, std::memory_order_acq_rel);
	}

	void Session::LoadDone()
	{
		if (!LoadOpen()) {
			return;
		}
		good_.fetch_add(1, std::memory_order_acq_rel);
		ended_.fetch_add(1, std::memory_order_acq_rel);
	}

	// ---------------------------------------------------------------- the saving thread

	bool Session::InStepLocked() const
	{
		return have_ && !LoadOpen() && stamp_ == ended_.load(std::memory_order_acquire) && !force_.load(std::memory_order_acquire) && cells.Ready() && cells.Read() == ids_;
	}

	bool Session::InStep()
	{
		const std::lock_guard hold(lock_);
		return InStepLocked();
	}

	State Session::Copy()
	{
		const std::lock_guard hold(lock_);
		return state_;
	}

	std::uint32_t Session::NewKey()
	{
		std::uint32_t bits = 0;
		if (!out_.random(&bits, sizeof(bits))) {
			bits = static_cast<std::uint32_t>(Mix(out_.micros() ^ out_.utcMs() ^ (++keys_ << 40) ^ ids_.key));
		}
		bits &= kIdLimit - 1;
		return bits ? bits : 1;
	}

	SaveReport Session::PreSave(const Clock& clock)
	{
		SaveReport                r;
		std::vector<std::uint8_t> bytes;
		std::uint64_t             begun = 0;
		{
			const std::lock_guard hold(lock_);
			if (LoadOpen()) {
				r.what = SaveReport::What::OpenLoad;
				return r;
			}
			if (!InStepLocked()) {
				return r;
			}
			r.seq = ids_.seq;
			r.key = ids_.key;
			if (newer_ || ids_.seq + 1 >= kIdLimit) {
				r.what = newer_ ? SaveReport::What::NewerFile : SaveReport::What::SeqFull;
				return r;
			}
			begun = out_.micros();
			r.what = SaveReport::What::Failed;  // from the store on: until the file is there
			ids_.seq += 1;
			ids_.key = NewKey();
			cells.Write(ids_);
			r.seq = ids_.seq;
			r.key = ids_.key;
			Moment m;
			m.seq = ids_.seq;
			m.key = ids_.key;
			m.amnesty = CurrentMode() == Mode::Amnesty;
			m.days = clock.have ? clock.days : static_cast<float>(hour_ / 24.0);
			m.gameVersion = out_.gameVersion;
			m.pluginVersion = out_.pluginVersion;
			m.utcMs = out_.utcMs();
			m.options = options_;
			if (out_.ledger) {
				out_.ledger->CopyQueue(stamp_, HourOf(m.days), state_.plugins, m.queued);
			}
			bytes = save::Write(state_, m);
			r.campaign = FolderName(state_.campaign);
		}
		r.serializeUs = out_.micros() - begun;
		r.bytes = static_cast<std::uint32_t>(bytes.size());
		r.write = out_.files->Write(r.campaign, FileName(r.seq, r.key), bytes);
		if (r.write.ok) {
			r.what = SaveReport::What::Written;
		} else {
			notice::Raise(notice::kFault_WriteFailed);
		}
		return r;
	}

	// ---------------------------------------------------------------- the frame job

	void Session::SetOptions(std::string text)
	{
		const std::lock_guard hold(lock_);
		options_ = std::move(text);
	}

	void Session::GiveUp()
	{
		preciseFor_.store(0, std::memory_order_release);  // only Frame makes it precise again
		const std::lock_guard hold(lock_);
		state_.backfillOwed = true;
		if (out_.spine) {
			out_.spine->ForgetBand();
		}
	}

	void Session::Frame(const Clock& clock)
	{
		bool reconciled = false;
		{
			const std::lock_guard hold(lock_);
			if (LoadOpen() || !cells.Ready()) {
				return;
			}
			const std::uint32_t ended = ended_.load(std::memory_order_acquire);
			const Ids           now = cells.Read();
			if (LoadOpen() || ended != ended_.load(std::memory_order_acquire)) {
				return;  // a load has begun since: its zeros are no new campaign
			}
			if (!have_ || now != ids_ || stamp_ != ended || force_.load(std::memory_order_acquire)) {
				preciseFor_.store(0, std::memory_order_release);  // until the ledger was held against this world, whatever kind of load it was
				Reconcile(now, ended);
				reconciled = true;
				if (out_.ledger) {
					out_.ledger->Renew();
				}
				if (out_.spine) {
					out_.spine->Renew();
				}
				if (out_.map) {
					out_.map->Forget();
				}
			}
			StepClock(clock);
		}
		if (out_.spine) {
			spine::Spine::Book book{ lock_, state_, hour_, clock.have, stamp_, out_.micros, &started_ };
			out_.spine->Frame(book);  // takes the state lock for what it changes
		}
		if (out_.ledger) {
			sites::Ledger::Book book{ lock_, state_, trusted_, stamp_, hour_, out_.utcMs(), out_.micros() / 1000, &started_ };
			out_.ledger->Frame(book);  // takes the state lock for each change
		}
		if (out_.trips || out_.map) {
			// A save adds to PLUG on its own thread (CopyQueue), and the table may move then. These two read names without the lock.
			const std::lock_guard hold(lock_);
			if (reconciled || names_.Names().size() != state_.plugins.Names().size()) {  // append only within a campaign
				names_ = state_.plugins;
			}
		}
		if (out_.trips) {
			out_.trips->Frame(state_, names_, stamp_, out_.micros() / 1000);
		}
		if (out_.map) {
			out_.map->Frame(state_, names_, out_.spine ? &out_.spine->Records() : nullptr, hour_, stamp_);
		}
		const std::lock_guard hold(lock_);
		Settle(reconciled, clock);
	}

	void Session::Reconcile(const Ids& now, std::uint32_t ended)
	{
		const std::uint32_t good = good_.load(std::memory_order_acquire);
		const bool          loaded = good != goodSeen_;  // a load ended well since the last reconcile
		if (now.NoCampaign()) {
			NewCampaign(loaded);
			loadedClock_ = loaded;
		} else if (have_ && now == ids_ && !loaded) {
			// Only a load that failed: the globals are the old ones again, and what is in memory is newer than its file.
			log::Line("LS reconcile why=failed load, seq=%u key=%06X: the state in memory stays", ids_.seq, ids_.key);
			loadedClock_ = true;
		} else {
			const std::lock_guard search(out_.files->gate);
			Open(now);
			loadedClock_ = true;
		}
		goodSeen_ = good;
		++states_;
		stamp_ = ended;
		force_.store(false, std::memory_order_release);
		have_ = true;
	}

	void Session::Settle(bool reconciled, const Clock& clock)
	{
		// fileDays_: the save's clock was not there yet, so whether the DLL was away is not known.
		const bool precise = trusted_ && !newer_ && !state_.backfillOwed && !fileDays_ && (!out_.ledger || out_.ledger->Settled());
		const std::uint32_t value = precise ? stamp_ + 1 : 0;
		const bool changed = preciseFor_.exchange(value, std::memory_order_acq_rel) != value;
		if (!reconciled) {
			if (changed) {
				log::Line("LS mode=%s backfill=%u", precise ? "precise" : "amnesty", state_.backfillOwed ? 1u : 0u);
			}
			return;
		}
		log::Line("LS reconciled campaign=%s seq=%u key=%06X mode=%s backfill=%u absent=%u loads=%u clock=%s", FolderName(state_.campaign).c_str(), ids_.seq, ids_.key,
			precise ? "precise" : "amnesty", state_.backfillOwed ? 1u : 0u, state_.dllAbsent ? 1u : 0u, stamp_, clock.have ? "there" : "none");
	}

	void Session::Fresh(const Campaign& campaign)
	{
		state_ = State{};
		state_.campaign = campaign;
		state_.world.seed = Fnv1a64(campaign.data(), campaign.size());
		state_.world.random[0] = Mix(state_.world.seed);
		state_.world.random[1] = Mix(state_.world.random[0]);
		startClock_ = true;
		hour_ = 0;
		fileDays_.reset();
	}

	void Session::NewCampaign(bool fromLoad)
	{
		Campaign bytes{};
		if (!out_.random(bytes.data(), bytes.size())) {
			const std::uint64_t a = Mix(out_.micros() ^ (++keys_ << 40)), b = Mix(out_.utcMs());
			std::memcpy(bytes.data(), &a, 8);
			bytes[8] = static_cast<std::uint8_t>(b);
		}
		bytes[0] |= bytes == Campaign{} ? 1 : 0;
		ids_ = Ids{};
		SetCampaign(ids_, bytes);
		cells.Write(ids_);
		Fresh(bytes);
		state_.backfillOwed = fromLoad;
		trusted_ = !fromLoad;
		newer_ = false;
		log::Line("LS campaign new %s: %s", FolderName(bytes).c_str(),
			fromLoad ? "the loaded save is from before this plugin; the sites it knows are entered before any may go" : "a new game or the main menu");
	}

	// The state of this save: its own file, else the nearest older one of the campaign, else an empty one (3.5).
	void Session::Open(const Ids& ids)
	{
		ids_ = ids;
		trusted_ = false;
		newer_ = std::find(blocked_.begin(), blocked_.end(), BytesOf(ids)) != blocked_.end();
		if (newer_) {
			Fresh(BytesOf(ids));
			return;
		}
		const std::string folder = FolderName(BytesOf(ids));
		if (TakeFile(ids, folder) || newer_) {
			return;
		}
		TakeBase(ids, folder);
		if (!newer_) {
			state_.backfillOwed = true;
			notice::Raise(notice::kFault_FileMissing);
		}
	}

	void Session::Block(const Campaign& campaign, const std::string& name)
	{
		blocked_.push_back(campaign);
		newer_ = true;
		Fresh(campaign);
		notice::Raise(notice::kFault_NewerFile);
		log::Line("LS !!!! %s was written by a newer version of this plugin: nothing is written for this campaign in this session", name.c_str());
	}

	bool Session::TakeFile(const Ids& ids, const std::string& folder)
	{
		const std::string name = FileName(ids.seq, ids.key);
		for (const bool trash : { false, true }) {
			std::vector<std::uint8_t> bytes;
			const FileRead            read = out_.files->Read(folder, name, trash, bytes);
			if (read != FileRead::Ok) {
				log::Line("LS !!!! %s%s is %s", trash ? "trash: " : "", name.c_str(), read == FileRead::Missing ? "not there" : "there but cannot be read");
				continue;
			}
			Loaded      loaded;
			const char* why = "";
			Verdict     verdict = save::Read(bytes.data(), bytes.size(), loaded, why);
			if (verdict != Verdict::Bad && (loaded.state.campaign != BytesOf(ids) || loaded.seq != ids.seq || loaded.key != ids.key)) {
				verdict = Verdict::Bad;
				why = "it is the file of another save";
			}
			if (verdict == Verdict::Newer) {
				Block(BytesOf(ids), name);
				return false;
			}
			if (verdict == Verdict::Bad) {
				const bool renamed = !trash && out_.files->MarkBad(folder, name);
				log::Line("LS !!!! %s%s is not a good file: %s%s", trash ? "trash: " : "", name.c_str(), why, renamed ? "; kept as .bad" : "");
				continue;
			}
			if (trash) {
				log::Line("LS %s taken back from trash%s", name.c_str(), out_.files->Move(folder, name, false) ? "" : " (it could not be moved)");
			}
			if (loaded.noLedger) {
				log::Line("LS %s is from before the site ledger: the sites the game knows are entered before any may go", name.c_str());
			}
			state_ = std::move(loaded.state);
			startClock_ = false;
			fileDays_ = loaded.days;
			hour_ = loaded.hour;
			trusted_ = true;
			log::Line("LS file %s: %zu bytes, format %u, hour %u, written by %08X, carried sections %zu, dropped %u", name.c_str(), bytes.size(), unsigned{ loaded.format },
				loaded.hour, loaded.pluginVersion, state_.carried.size(), loaded.dropped);
			return true;
		}
		return false;
	}

	void Session::TakeBase(const Ids& ids, const std::string& folder)
	{
		// The nearest older file may have been moved to trash\ by the retention.
		struct Base : FileInfo
		{
			bool trash = false;
		};
		std::vector<Base> files;
		for (const bool trash : { false, true }) {
			for (const FileInfo& f : out_.files->List(folder, trash)) {
				if (f.seq <= ids.seq) {
					files.push_back({ f, trash });
				}
			}
		}
		std::stable_sort(files.begin(), files.end(), [](const Base& a, const Base& b) { return a.seq != b.seq ? a.seq > b.seq : a.modifiedMs > b.modifiedMs; });
		for (const Base& f : files) {
			std::vector<std::uint8_t> bytes;
			Loaded                    loaded;
			const char*               why = "";
			if (out_.files->Read(folder, f.name, f.trash, bytes) != FileRead::Ok) {
				continue;
			}
			const Verdict verdict = save::Read(bytes.data(), bytes.size(), loaded, why);
			if (verdict == Verdict::Newer) {
				Block(BytesOf(ids), f.name);
				return;
			}
			if (verdict == Verdict::Bad || loaded.state.campaign != BytesOf(ids)) {
				log::Line("LS !!!! %s%s is not a good file: %s%s", f.trash ? "trash: " : "", f.name.c_str(), verdict == Verdict::Bad ? why : "it is of another campaign",
					!f.trash && out_.files->MarkBad(folder, f.name) ? "; kept as .bad" : "");
				continue;
			}
			state_ = std::move(loaded.state);
			startClock_ = false;
			hour_ = loaded.hour;
			fileDays_.reset();
			log::Line("LS !!!! this save has no file: %s%s of the same campaign is the base, not verified", f.trash ? "trash: " : "", f.name.c_str());
			return;
		}
		Fresh(BytesOf(ids));
		log::Line("LS !!!! this save has no file and its campaign has no older one: an empty state");
	}

	void Session::StepClock(const Clock& clock)
	{
		if (!clock.have) {
			return;
		}
		if (fileDays_) {
			const double ahead = static_cast<double>(clock.days) - static_cast<double>(*fileDays_);
			// The line tells whether the 15 minutes are a good number: what a load moves the clock by.
			log::Line("LS the save's clock is %.2f game minutes ahead of its file's (played without this plugin: above %.0f)", ahead * 24 * 60, limits::kDllAbsentDays * 24 * 60);
			if (ahead > limits::kDllAbsentDays) {
				state_.dllAbsent = state_.backfillOwed = true;
				log::Line("LS the save is %.2f hours ahead of its file: played without this plugin; mode=amnesty backfill=1", ahead * 24);
			}
			fileDays_.reset();
		}
		World&              w = state_.world;
		const std::uint32_t hour = hour_ = HourOf(clock.days);
		if (startClock_) {
			w.startHour = w.tickHour = hour;
			startClock_ = false;
		} else if (hour < w.tickHour) {
			log::Line("%s tick=%u now=%u campaign=%s", loadedClock_ ? "LS the state's clock is ahead of the loaded save:" : "LS !!!! clock went back", w.tickHour, hour,
				FolderName(state_.campaign).c_str());
			w.tickHour = hour;
		} else if (!out_.spine) {
			w.tickHour = hour;
		}  // else the world runs one tick for each hour in between (spine/Tick.h), or they wait until it can
		loadedClock_ = false;
	}
}
