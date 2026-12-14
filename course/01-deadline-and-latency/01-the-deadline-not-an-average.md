# 1.1 The deadline is not an average

**Question:** If the mean latency is 210 µs and the deadline is 1,000 µs, why does the controller still miss cycles?

Start with the graph the team already has. It plots one number per minute: the average end-to-end latency. The line sits near 210 µs, far below the 1,000 µs deadline. It looks like a system with almost five times the necessary margin. Then a production log shows six late actuator commands in the last minute.

The average was never the requirement. The requirement is that each sample finishes before its own deadline. A distribution can have a comfortable center and a tail that crosses the line. The average compresses that tail into a single number and hides it.

## Define the event before measuring it

**Latency** is the time between two defined events. "The service takes 200 µs" is incomplete until we say 200 µs from what to what. In this course, end-to-end latency starts when the sensor sample becomes available to the program and ends when the actuator command is visible at the output. That boundary excludes the sensor's own sampling delay and the actuator's mechanical response unless we explicitly include them.

**Jitter** is variation in latency or in start time. A task that always takes 500 µs is easier to schedule than one that usually takes 100 µs and occasionally takes 2 ms. Jitter is often more important than the mean because the deadline is a worst-case promise.

**Throughput** is how many items the system completes per unit time. A batch that processes 64 packets in one syscall may improve throughput while making the first packet wait for the other 63. Throughput and latency can move in opposite directions.

**Tail latency** is the high end of the latency distribution. The 99th percentile is the value below which 99% of samples fall. The 99.9th and 99.99th percentiles describe rarer events. There is no universal "good" percentile; it comes from the requirement and the cost of a miss.

For a 1 kHz loop, the arithmetic is unforgiving. One thousand samples per second means 60,000 per minute. Missing one sample in 10,000 is a 99.99% success rate, but it still produces about six misses per minute. If the requirement is one miss per day, the success rate must be much higher. A percentile requirement is a statement about how often failure is allowed, not a decoration on a dashboard.

## The first attempt: make the average faster

The obvious response is to optimize the hot function. The team removes a temporary allocation, rewrites a filter loop, and compiles with a more aggressive optimization level. The mean falls from 260 µs to 210 µs. The late count barely changes.

That result is not mysterious. The optimization improved the common path. The misses came from events that are rare enough to barely affect the mean: a page fault after a lazy allocation, a scheduler wake-up after a lock, an interrupt on the wrong core, or a queue that filled during a burst. A 1,800 µs event in one sample out of 10,000 adds only 0.18 µs to the average. The average is structurally the wrong instrument for finding it.

This is the first lesson of the course: **optimize the distribution that the deadline actually constrains.** Count late samples. Look at the worst cases. Keep the full histogram, not only a summary.

## Where the tail comes from

A useful first model separates waiting from doing:

$$
T_{\text{end-to-end}} = T_{\text{wait}} + T_{\text{service}} + T_{\text{handoff}}.
$$

$T_{\text{wait}}$ is time spent ready but not running, or waiting behind other work. $T_{\text{service}}$ is time spent executing the required instructions, including memory stalls. $T_{\text{handoff}}$ is time to move the result to the next stage, such as a queue, a syscall, or a device.

The mean is often dominated by service time. The tail is often dominated by waiting. A thread that usually runs immediately can wait behind an interrupt handler, a higher-priority task, or a lock holder. A buffer that usually hits in cache can fault or miss the TLB. A queue that usually has space can become full during a burst.

![A latency histogram with a healthy center and a sparse tail crossing the deadline.](../../diagrams/latency-tail.svg)

*Figure 1. The center of the distribution says little about deadline compliance. The tail contains the samples that fail. The bin width and sample count matter: a coarse histogram can hide every miss.*

## The simple queueing model

Consider a stage that receives work at rate $\lambda$ and takes an average time $S$ per item. Its **utilization** is

$$
\rho = \lambda S.
$$

If $\lambda = 1{,}000$ samples/s and $S = 400\,\mu s = 0.0004$ s, then $\rho = 0.4$. The stage is busy 40% of the time on average. That sounds comfortable. But queueing delay is not linear in utilization. For a simple memoryless queue, the mean waiting time grows roughly as $\rho/(1-\rho)$ times the service time. At 40% utilization the factor is about 0.67; at 90% it is 9; at 99% it is 99.

The exact formula depends on arrival and service distributions. The durable point is that **a system with spare average capacity can still have a long tail when arrivals bunch up.** A burst of ten samples arriving together, or a stage that occasionally takes ten times longer, creates a queue that the average utilization never shows.

This is why "we use only 40% of the CPU" is not a latency argument. It is a throughput argument. The deadline depends on the worst inter-arrival pattern, the longest service time, and the policy for what happens when the queue is full.

## Hard, firm, and soft deadlines

A **hard deadline** must never be missed. A late aircraft control surface command is a failure even if it is only 200 µs late. A **firm deadline** makes a late result useless, but the system may continue. A **soft deadline** allows value to degrade gradually; a video frame that arrives late may be dropped or shown with a stutter.

The category changes the engineering. A hard deadline needs a worst-case argument, a reserve, and a failure policy for the case where the argument is wrong. A soft deadline can tolerate a tail if the user experience remains acceptable. Do not use the word "real-time" as if it settles the question. Ask what happens when the result is late.

The 1 kHz controller is treated as hard in this course. The course still measures distributions rather than claiming a proof. A measured maximum is evidence about a finite test, not a theorem about every future run.

## Measure the right failure

At minimum, record:

- the number of samples and the observation interval;
- the deadline and the success criterion;
- the full latency histogram or the raw samples;
- the count, size, and time of misses;
- the percentile values with the sample count beside them;
- the measurement boundary and clock source.

The worst single number is useful for diagnosis but dangerous as a summary. A maximum can come from a debugger, a background backup, or a one-time startup effect that will never recur. The distribution and the context tell you whether it is part of the system or an artifact of the test.

## Practice

Run the [latency-budget lab](../../labs/01-latency-budget/README.md). Predict the shape of the wake-up distribution before running it: a tight cluster around the requested interval, with a few much larger values. Then run it once while the machine is idle and once while another CPU-heavy process is running. Compare the tails, not only the means. Keep both raw outputs.

Then write a one-sentence requirement for the 1 kHz loop that includes the deadline, the success rate, and the observation window. For example: "99.999% of samples must complete within 1,000 µs over any one-hour window." Notice how much harder that is to prove than "the average is 210 µs."

## Check your understanding

1. Why can a system with 40% average utilization still have a long queue?
2. What is the difference between latency and jitter?
3. Why is a measured maximum not a proof of a hard deadline?

**Answers:** (1) Arrivals and service times vary; bursts can create a queue even when the long-run average has spare capacity. (2) Latency is the time from a defined start to a defined end; jitter is variation in that time or in start time. (3) It is evidence from a finite test on one configuration. A different load, input, or machine can produce a worse case.

## Sources

- Giorgio Buttazzo, *Hard Real-Time Computing Systems*, for deadline categories, scheduling, and the distinction between average and worst-case reasoning.
- Leonard Kleinrock, *Queueing Systems, Volume 1*, for the utilization and waiting-time model used here.
- Gil Tene's talks on latency measurement, for the warning that averages and naive percentiles hide stalls; the coordinated-omission discussion in Lesson 1.3 builds on this.
- The [Linux `sched` documentation](https://docs.kernel.org/scheduler/) for scheduler concepts used later in the course.
