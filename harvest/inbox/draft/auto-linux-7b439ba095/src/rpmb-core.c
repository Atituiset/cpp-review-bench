// AUTO-DRAFT from torvalds/linux PR #4f069ab1ec243e6b60dc438772905855c60774e8
void rpmb_dev_put(struct rpmb_dev *rdev)
{
	if (rdev)
		put_device(&rdev->dev);
}
/* …（同文件无关代码省略）… */
 * @rsp:	rpmb response frames
 * @rsp_len:	length of rpmb response frames in bytes
 *
 * Returns: < 0 on failure
 */
int rpmb_route_frames(struct rpmb_dev *rdev, u8 *req,
		      unsigned int req_len, u8 *rsp, unsigned int rsp_len)
{
	if (!req || !req_len || !rsp || !rsp_len)
		return -EINVAL;

	return rdev->descr.route_frames(rdev->dev.parent, req, req_len,
					rsp, rsp_len);
}
/* …（同文件无关代码省略）… */
{
	struct rpmb_dev *rdev = to_rpmb_dev(dev);

	ida_free(&rpmb_ida, rdev->id);
	kfree(rdev->descr.dev_id);
	kfree(rdev);
/* …（同文件无关代码省略）… */
 * rpmb_dev_unregister() - unregister RPMB partition from the RPMB subsystem
 * @rdev: the rpmb device to unregister
 *
 * This function should be called from the release function of the
 * underlying device used when the RPMB device was registered.
 *
 * Returns: < 0 on failure
 */
/* …（同文件无关代码省略）… */
	if (!rdev)
		return -EINVAL;

	device_del(&rdev->dev);

	rpmb_dev_put(rdev);
/* …（同文件无关代码省略）… */
	rdev = kzalloc_obj(*rdev);
	if (!rdev)
		return ERR_PTR(-ENOMEM);
	rdev->descr = *descr;
	rdev->descr.dev_id = kmemdup(descr->dev_id, descr->dev_id_len,
				     GFP_KERNEL);
/* …（同文件无关代码省略）… */
err_free_dev_id:
	kfree(rdev->descr.dev_id);
err_free_rdev:
	kfree(rdev);
	return ERR_PTR(ret);
}
